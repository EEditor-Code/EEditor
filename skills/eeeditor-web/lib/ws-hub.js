'use strict';

/**
 * Minimal zero-dependency WebSocket hub for the EEditor Web demo.
 *
 * Clients connect to /ws?role=editor|preview&token=...
 *  - editor  -> preview : previewUpdate / applyCssVars / pickMode / select / viewport
 *  - preview -> editor : picked / ready / error
 *  - editor  -> daemon  : apply (handled by onApply callback, reply applyResult)
 */

const crypto = require('crypto');

const WS_GUID = '258EAFA5-E914-47DA-95CA-C5AB0DC85B11';

function acceptKey(key) {
  return crypto.createHash('sha1').update(key + WS_GUID).digest('base64');
}

function encodeFrame(payload, opcode) {
  const data = Buffer.isBuffer(payload) ? payload : Buffer.from(String(payload), 'utf8');
  const op = typeof opcode === 'number' ? opcode : 0x1;
  const len = data.length;
  let header;
  if (len < 126) {
    header = Buffer.alloc(2);
    header[1] = len;
  } else if (len < 65536) {
    header = Buffer.alloc(4);
    header[1] = 126;
    header.writeUInt16BE(len, 2);
  } else {
    header = Buffer.alloc(10);
    header[1] = 127;
    header.writeBigUInt64BE(BigInt(len), 2);
  }
  header[0] = 0x80 | op;
  return Buffer.concat([header, data]);
}

class WsHub {
  constructor(options) {
    this.token = options.token;
    this.onApply = options.onApply || (() => ({ ok: false, message: 'apply not configured' }));
    this.log = options.log || (() => {});
    this.clients = new Set();
    this.nextClientId = 1;
  }

  attach(server) {
    server.on('upgrade', (req, socket) => this.handleUpgrade(req, socket));
  }

  handleUpgrade(req, socket) {
    let url;
    try {
      url = new URL(req.url, 'http://127.0.0.1');
    } catch (_) {
      socket.write('HTTP/1.1 400 Bad Request\r\n\r\n');
      socket.destroy();
      return;
    }
    if (url.pathname !== '/ws') {
      socket.write('HTTP/1.1 404 Not Found\r\n\r\n');
      socket.destroy();
      return;
    }
    const role = url.searchParams.get('role');
    const token = url.searchParams.get('token');
    if ((role !== 'editor' && role !== 'preview') || token !== this.token) {
      socket.write('HTTP/1.1 401 Unauthorized\r\n\r\n');
      socket.destroy();
      return;
    }
    const origin = req.headers.origin;
    if (origin) {
      try {
        const originHost = new URL(origin).hostname;
        if (originHost !== '127.0.0.1' && originHost !== 'localhost') {
          socket.write('HTTP/1.1 403 Forbidden\r\n\r\n');
          socket.destroy();
          return;
        }
      } catch (_) {
        socket.write('HTTP/1.1 403 Forbidden\r\n\r\n');
        socket.destroy();
        return;
      }
    }
    const key = req.headers['sec-websocket-key'];
    if (!key) {
      socket.write('HTTP/1.1 400 Bad Request\r\n\r\n');
      socket.destroy();
      return;
    }

    socket.write(
      'HTTP/1.1 101 Switching Protocols\r\n'
      + 'Upgrade: websocket\r\n'
      + 'Connection: Upgrade\r\n'
      + `Sec-WebSocket-Accept: ${acceptKey(key)}\r\n\r\n`
    );
    socket.setNoDelay(true);

    const client = {
      id: this.nextClientId++,
      role,
      socket,
      buffer: Buffer.alloc(0),
      fragments: null,
      closed: false
    };
    this.clients.add(client);
    this.log(`[ws] ${role}#${client.id} connected (editors=${this.countRole('editor')}, previews=${this.countRole('preview')})`);

    socket.on('data', (chunk) => {
      client.buffer = Buffer.concat([client.buffer, chunk]);
      this.drainFrames(client);
    });
    const cleanup = () => this.removeClient(client);
    socket.on('close', cleanup);
    socket.on('error', cleanup);

    this.broadcastState();
  }

  removeClient(client) {
    if (client.closed) {
      return;
    }
    client.closed = true;
    this.clients.delete(client);
    this.log(`[ws] ${client.role}#${client.id} disconnected`);
    this.broadcastState();
  }

  countRole(role) {
    let count = 0;
    for (const client of this.clients) {
      if (!client.closed && client.role === role) {
        count += 1;
      }
    }
    return count;
  }

  broadcastState() {
    const state = {
      type: 'state',
      editors: this.countRole('editor'),
      previews: this.countRole('preview')
    };
    this.broadcast(state, 'editor');
    this.broadcast(state, 'preview');
  }

  send(client, obj) {
    if (!client || client.closed) {
      return;
    }
    try {
      client.socket.write(encodeFrame(JSON.stringify(obj)));
    } catch (err) {
      this.log(`[ws] send to ${client.role}#${client.id} failed: ${err.message}`);
    }
  }

  broadcast(obj, role) {
    for (const client of this.clients) {
      if (client.role === role) {
        this.send(client, obj);
      }
    }
  }

  drainFrames(client) {
    while (!client.closed) {
      const buf = client.buffer;
      if (buf.length < 2) {
        return;
      }
      const b1 = buf[0];
      const b2 = buf[1];
      const fin = (b1 & 0x80) !== 0;
      const opcode = b1 & 0x0f;
      const masked = (b2 & 0x80) !== 0;
      let len = b2 & 0x7f;
      let offset = 2;
      if (len === 126) {
        if (buf.length < offset + 2) {
          return;
        }
        len = buf.readUInt16BE(offset);
        offset += 2;
      } else if (len === 127) {
        if (buf.length < offset + 8) {
          return;
        }
        len = Number(buf.readBigUInt64BE(offset));
        offset += 8;
      }
      let mask = null;
      if (masked) {
        if (buf.length < offset + 4) {
          return;
        }
        mask = buf.subarray(offset, offset + 4);
        offset += 4;
      }
      if (buf.length < offset + len) {
        return;
      }
      let payload = Buffer.from(buf.subarray(offset, offset + len));
      if (mask) {
        for (let i = 0; i < payload.length; ++i) {
          payload[i] ^= mask[i & 3];
        }
      }
      client.buffer = buf.subarray(offset + len);

      if (opcode === 0x8) {
        try {
          client.socket.end(encodeFrame(Buffer.alloc(0), 0x8));
        } catch (_) {
          /* ignore */
        }
        this.removeClient(client);
        return;
      }
      if (opcode === 0x9) {
        try {
          client.socket.write(encodeFrame(payload, 0xA));
        } catch (_) {
          /* ignore */
        }
        continue;
      }
      if (opcode === 0xA) {
        continue;
      }
      if (opcode === 0x1 || opcode === 0x2) {
        if (fin) {
          this.handleText(client, payload.toString('utf8'));
        } else {
          client.fragments = [payload];
        }
        continue;
      }
      if (opcode === 0x0 && client.fragments) {
        client.fragments.push(payload);
        if (fin) {
          const full = Buffer.concat(client.fragments);
          client.fragments = null;
          this.handleText(client, full.toString('utf8'));
        }
      }
    }
  }

  handleText(client, text) {
    let msg;
    try {
      msg = JSON.parse(text);
    } catch (_) {
      this.log(`[ws] invalid json from ${client.role}#${client.id}`);
      return;
    }
    if (!msg || typeof msg !== 'object') {
      return;
    }
    if (client.role === 'editor') {
      this.handleEditorMessage(client, msg);
    } else {
      this.handlePreviewMessage(client, msg);
    }
  }

  handleEditorMessage(client, msg) {
    switch (msg.type) {
      case 'apply': {
        const result = this.onApply(msg.config);
        this.log(`[ws] apply from editor#${client.id}: ${result.ok ? 'ok' : 'failed'} - ${result.message || ''}`);
        this.send(client, {
          type: 'applyResult',
          ok: !!result.ok,
          message: result.message || '',
          diff: result.diff || ''
        });
        if (result.ok) {
          this.broadcastState();
        }
        break;
      }
      case 'previewUpdate':
      case 'applyCssVars':
      case 'pickMode':
      case 'select':
      case 'viewport':
        this.broadcast(msg, 'preview');
        if (msg.type === 'pickMode') {
          this.log(`[ws] pickMode=${!!msg.enabled} (from editor#${client.id})`);
        }
        break;
      default:
        this.log(`[ws] unknown editor message type=${msg.type}`);
        break;
    }
  }

  handlePreviewMessage(client, msg) {
    switch (msg.type) {
      case 'picked':
        this.log(`[ws] picked dataEeId="${msg.dataEeId || ''}" from preview#${client.id}`);
        this.broadcast(msg, 'editor');
        break;
      case 'ready':
        this.log(`[ws] preview#${client.id} ready url=${msg.url || ''}`);
        this.broadcast(msg, 'editor');
        break;
      case 'error':
        this.broadcast(msg, 'editor');
        break;
      default:
        break;
    }
  }
}

module.exports = { WsHub };
