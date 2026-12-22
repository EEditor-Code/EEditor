'use strict';

/**
 * EEditor Web daemon (skill edition).
 *
 * Serves the bundled WASM editor (assets/editor), the target project preview
 * (injecting the preview bridge on the fly for HTML), REST config/apply APIs
 * and the editor <-> preview WebSocket hub.
 */

const crypto = require('crypto');
const fs = require('fs');
const http = require('http');
const path = require('path');

const { ProjectStore } = require('./project-store');
const { WsHub } = require('./ws-hub');

const MIME_TYPES = {
  '.html': 'text/html; charset=utf-8',
  '.htm': 'text/html; charset=utf-8',
  '.js': 'text/javascript; charset=utf-8',
  '.mjs': 'text/javascript; charset=utf-8',
  '.css': 'text/css; charset=utf-8',
  '.json': 'application/json; charset=utf-8',
  '.wasm': 'application/wasm',
  '.svg': 'image/svg+xml',
  '.png': 'image/png',
  '.jpg': 'image/jpeg',
  '.jpeg': 'image/jpeg',
  '.gif': 'image/gif',
  '.ico': 'image/x-icon',
  '.ttf': 'font/ttf',
  '.woff': 'font/woff',
  '.woff2': 'font/woff2',
  '.txt': 'text/plain; charset=utf-8',
  '.map': 'application/json; charset=utf-8'
};

function sendJson(res, status, body) {
  const payload = JSON.stringify(body, null, 2);
  res.writeHead(status, {
    'Content-Type': 'application/json; charset=utf-8',
    'Cache-Control': 'no-store',
    'Content-Length': Buffer.byteLength(payload)
  });
  res.end(payload);
}

function sendText(res, status, text) {
  res.writeHead(status, {
    'Content-Type': 'text/plain; charset=utf-8',
    'Cache-Control': 'no-store'
  });
  res.end(text);
}

function isAllowedOrigin(req) {
  const origin = req.headers.origin;
  if (!origin) {
    return true;
  }
  try {
    const host = new URL(origin).hostname;
    return host === '127.0.0.1' || host === 'localhost';
  } catch (_) {
    return false;
  }
}

function readBody(req, limitBytes) {
  return new Promise((resolve, reject) => {
    const chunks = [];
    let size = 0;
    req.on('data', (chunk) => {
      size += chunk.length;
      if (size > limitBytes) {
        reject(new Error('request body too large'));
        req.destroy();
        return;
      }
      chunks.push(chunk);
    });
    req.on('end', () => resolve(Buffer.concat(chunks).toString('utf8')));
    req.on('error', reject);
  });
}

function injectBridgeHtml(htmlText) {
  // Avoid double-injection when the page already loads a local bridge or was injected.
  if (/__eeeditor__\/bridge\.js/i.test(htmlText)
      || /eeeditor-preview-bridge\.js/i.test(htmlText)) {
    return htmlText;
  }
  const tag = '  <script src="/__eeeditor__/bridge.js"></script>\n';
  if (/<\/body>/i.test(htmlText)) {
    return htmlText.replace(/<\/body>/i, `${tag}</body>`);
  }
  return htmlText + '\n' + tag;
}

function resolveSafePath(root, urlPath) {
  let decoded;
  try {
    decoded = decodeURIComponent(urlPath);
  } catch (_) {
    return null;
  }
  const relative = decoded.startsWith('/') ? decoded : '/' + decoded;
  const filePath = path.resolve(root, '.' + relative);
  if (filePath !== root && !filePath.startsWith(root + path.sep)) {
    return null;
  }
  return filePath;
}

function serveStatic(baseDir, urlPath, res, options) {
  const root = path.resolve(baseDir);
  const filePath = resolveSafePath(root, !urlPath || urlPath === '/' ? '/index.html' : urlPath);
  if (filePath == null) {
    sendText(res, 403, 'Forbidden');
    return;
  }
  let stat;
  try {
    stat = fs.statSync(filePath);
  } catch (_) {
    sendText(res, 404, 'Not Found');
    return;
  }
  const target = stat.isDirectory() ? path.join(filePath, 'index.html') : filePath;
  let data;
  try {
    data = fs.readFileSync(target);
  } catch (_) {
    sendText(res, 404, 'Not Found');
    return;
  }
  const ext = path.extname(target).toLowerCase();
  const mime = MIME_TYPES[ext] || 'application/octet-stream';
  if (options && options.injectBridge && (ext === '.html' || ext === '.htm')) {
    const injected = injectBridgeHtml(data.toString('utf8'));
    const payload = Buffer.from(injected, 'utf8');
    res.writeHead(200, {
      'Content-Type': mime,
      'Content-Length': payload.length,
      'Cache-Control': 'no-store'
    });
    res.end(payload);
    return;
  }
  res.writeHead(200, {
    'Content-Type': mime,
    'Content-Length': data.length,
    'Cache-Control': 'no-store'
  });
  res.end(data);
}

function splitHostHtml(projectTitle, tokenHint) {
  const title = String(projectTitle || 'EEditor Web').replace(/[<>&]/g, '');
  return `<!doctype html>
<html lang="zh-CN">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>EEditor Web · ${title}</title>
  <style>
    * { box-sizing: border-box; }
    html, body { margin: 0; height: 100%; background: #0b1120; color: #e5e7eb; font-family: "Segoe UI", system-ui, sans-serif; overflow: hidden; }
    header { height: 44px; display: flex; align-items: center; gap: 16px; padding: 0 16px; background: #111827; border-bottom: 1px solid #1f2937; font-size: 13px; }
    header .brand { font-weight: 700; letter-spacing: .02em; }
    header .title { color: #94a3b8; }
    header .links { margin-left: auto; display: flex; gap: 14px; }
    header a { color: #93c5fd; text-decoration: none; }
    header a:hover { color: #bfdbfe; }
    main { display: flex; height: calc(100% - 44px); }
    .pane { position: relative; min-width: 0; height: 100%; }
    .pane.editor { flex: 0 0 46%; min-width: 280px; }
    .pane.preview { flex: 1 1 auto; min-width: 320px; background: #0b1120; }
    .splitter { flex: 0 0 7px; cursor: col-resize; background: #111827; position: relative; touch-action: none; }
    .splitter::after { content: ""; position: absolute; top: 0; bottom: 0; left: 3px; width: 1px; background: #334155; transition: background .12s; }
    .splitter:hover::after, .splitter.dragging::after { background: #3b82f6; width: 2px; left: 2.5px; }
    .splitter.dragging { background: #0f172a; }
    body.__ee_resizing .pane { pointer-events: none; }
    iframe { width: 100%; height: 100%; border: 0; display: block; }
  </style>
</head>
<body>
  <header>
    <span class="brand">EEditor Web</span>
    <span class="title">${title} · live editing demo (token ${tokenHint}…)</span>
    <span class="links">
      <a href="/editor/" target="_blank" rel="noopener">Open editor in new tab</a>
      <a href="/preview/" target="_blank" rel="noopener">Open preview in new tab</a>
    </span>
  </header>
  <main>
    <section class="pane editor"><iframe src="/editor/" title="EEditor Web editor"></iframe></section>
    <div class="splitter" id="splitter" role="separator" aria-orientation="vertical" aria-label="Resize editor and preview panes"></div>
    <section class="pane preview"><iframe src="/preview/" title="Live preview"></iframe></section>
  </main>
  <script>
    (function () {
      var splitter = document.getElementById('splitter');
      var main = document.querySelector('main');
      var left = document.querySelector('.pane.editor');
      if (!splitter || !main || !left) return;
      var ratio = 0.46;
      try {
        var saved = parseFloat(localStorage.getItem('eeeditor.splitRatio'));
        if (saved > 0.1 && saved < 0.9) ratio = saved;
      } catch (e) {}
      function apply(r) {
        var minRatio = 280 / Math.max(main.clientWidth, 1);
        var maxRatio = 1 - 320 / Math.max(main.clientWidth, 1);
        if (maxRatio < minRatio) { minRatio = maxRatio = 0.5; }
        r = Math.max(minRatio, Math.min(maxRatio, r));
        left.style.flex = '0 0 ' + (r * 100) + '%';
        return r;
      }
      ratio = apply(ratio);
      var dragging = false;
      function move(clientX) {
        var rect = main.getBoundingClientRect();
        ratio = apply((clientX - rect.left) / Math.max(rect.width, 1));
      }
      function stop() {
        if (!dragging) return;
        dragging = false;
        splitter.classList.remove('dragging');
        document.body.classList.remove('__ee_resizing');
        document.body.style.cursor = '';
        document.body.style.userSelect = '';
        window.removeEventListener('mousemove', onMouseMove);
        window.removeEventListener('mouseup', onMouseUp);
        window.removeEventListener('touchmove', onTouchMove);
        window.removeEventListener('touchend', stop);
        try { localStorage.setItem('eeeditor.splitRatio', String(ratio)); } catch (e) {}
      }
      function onMouseMove(e) { if (dragging) move(e.clientX); }
      function onMouseUp() { stop(); }
      function onTouchMove(e) { if (dragging) { move(e.touches[0].clientX); e.preventDefault(); } }
      splitter.addEventListener('mousedown', function (e) {
        dragging = true;
        splitter.classList.add('dragging');
        document.body.classList.add('__ee_resizing');
        document.body.style.cursor = 'col-resize';
        document.body.style.userSelect = 'none';
        window.addEventListener('mousemove', onMouseMove);
        window.addEventListener('mouseup', onMouseUp);
        e.preventDefault();
      });
      splitter.addEventListener('touchstart', function () {
        dragging = true;
        splitter.classList.add('dragging');
        document.body.classList.add('__ee_resizing');
        window.addEventListener('touchmove', onTouchMove, { passive: false });
        window.addEventListener('touchend', stop);
      }, { passive: true });
      window.addEventListener('resize', function () { ratio = apply(ratio); });
    })();
  </script>
</body>
</html>`;
}

/**
 * Start the local daemon.
 * options: { projectDir, editorDir, port, token, bridgePath, log }
 * Resolves to { server, port, token, url, hub, store }.
 */
function startServer(options) {
  const opts = options || {};
  const projectDir = path.resolve(opts.projectDir || '.');
  const editorDir = path.resolve(opts.editorDir || path.join(__dirname, '..', 'assets', 'editor'));
  const bridgePath = path.resolve(opts.bridgePath || path.join(__dirname, '..', 'templates', 'preview-bridge.js'));
  const log = opts.log || function () {};
  const token = opts.token || crypto.randomBytes(16).toString('hex');

  if (!fs.existsSync(path.join(projectDir, 'eeeditor.schema.json'))) {
    throw new Error(`eeeditor.schema.json not found in ${projectDir} (run "eeeditor-web init --project ${projectDir}" first)`);
  }
  if (!fs.existsSync(path.join(editorDir, 'index.html'))) {
    throw new Error(`editor assets not found: ${path.join(editorDir, 'index.html')}`);
  }
  if (!fs.existsSync(bridgePath)) {
    throw new Error(`preview bridge template not found: ${bridgePath}`);
  }

  const store = new ProjectStore(projectDir);
  store.loadSchema();
  store.getConfig();
  store.syncDerivedFiles();

  const hub = new WsHub({
    token,
    onApply: (config) => {
      const values = config && typeof config === 'object' && config.values ? config.values : config;
      return store.applyConfig(values);
    },
    log
  });

  const server = http.createServer(async (req, res) => {
    try {
      const method = req.method || 'GET';
      const parsed = new URL(req.url || '/', 'http://127.0.0.1');
      const pathname = parsed.pathname;

      if (method === 'GET' && pathname === '/__eeeditor__/bridge.js') {
        const data = fs.readFileSync(bridgePath);
        res.writeHead(200, {
          'Content-Type': 'text/javascript; charset=utf-8',
          'Content-Length': data.length,
          'Cache-Control': 'no-store'
        });
        res.end(data);
        return;
      }
      if (method === 'GET' && pathname === '/api/session') {
        sendJson(res, 200, {
          token,
          wsPath: '/ws',
          project: store.getSchema().project || 'EEditor Web',
          editorUrl: '/editor/',
          previewUrl: '/preview/'
        });
        return;
      }
      if (method === 'GET' && pathname === '/api/schema') {
        sendJson(res, 200, store.getSchema());
        return;
      }
      if (method === 'GET' && pathname === '/api/config') {
        sendJson(res, 200, store.getConfig());
        return;
      }
      if (method === 'POST' && pathname === '/api/apply') {
        if (!isAllowedOrigin(req)) {
          sendJson(res, 403, { ok: false, message: 'forbidden origin' });
          return;
        }
        let body;
        try {
          body = JSON.parse(await readBody(req, 1024 * 1024));
        } catch (err) {
          sendJson(res, 400, { ok: false, message: `invalid json: ${err.message}` });
          return;
        }
        const values = body && body.config && body.config.values
          ? body.config.values
          : (body && body.values ? body.values : body);
        const result = store.applyConfig(values);
        sendJson(res, result.ok ? 200 : 400, result);
        return;
      }
      if (method === 'GET' && pathname === '/') {
        const html = splitHostHtml(store.getSchema().project, token.slice(0, 6));
        res.writeHead(200, {
          'Content-Type': 'text/html; charset=utf-8',
          'Content-Length': Buffer.byteLength(html),
          'Cache-Control': 'no-store'
        });
        res.end(html);
        return;
      }
      if (method === 'GET' && (pathname === '/editor' || pathname === '/preview')) {
        res.writeHead(302, { Location: `${pathname}/${parsed.search}` });
        res.end();
        return;
      }
      if (method === 'GET' && (pathname === '/editor/' || pathname.startsWith('/editor/'))) {
        serveStatic(editorDir, pathname.slice('/editor'.length), res, { injectBridge: false });
        return;
      }
      if (method === 'GET' && (pathname === '/preview/' || pathname.startsWith('/preview/'))) {
        serveStatic(projectDir, pathname.slice('/preview'.length), res, { injectBridge: true });
        return;
      }
      sendText(res, 404, 'Not Found');
    } catch (err) {
      log('[daemon] request error: ' + (err && err.stack ? err.stack : String(err)));
      if (!res.headersSent) {
        sendJson(res, 500, { ok: false, message: err.message });
      } else {
        res.end();
      }
    }
  });

  hub.attach(server);

  return new Promise((resolve, reject) => {
    server.on('error', reject);
    server.listen(opts.port === undefined ? 4173 : opts.port, '127.0.0.1', () => {
      const address = server.address();
      const port = address.port;
      resolve({
        server,
        port,
        token,
        url: `http://127.0.0.1:${port}/`,
        hub,
        store
      });
    });
  });
}

module.exports = { startServer };
