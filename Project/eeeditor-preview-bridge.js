/* EEditor Web Preview Bridge (dev-only).
 *
 * Connects to the local WebDaemon over WebSocket with role=preview and:
 *  - applies live CSS variables / text content pushed by EEditor Web
 *  - enters element-pick mode and reports picked elements (data-ee-id + selector + rect + style)
 *  - highlights elements selected from the editor
 *
 * Not included in production builds — remove this script for shipping.
 */
(function () {
  'use strict';

  const OVERLAY_ID = '__eeeditor_pick_overlay';
  let ws = null;
  let picking = false;
  let reconnectTimer = null;
  let overlay = null;

  function log() {
    try {
      console.log.apply(console, ['[EEditor preview]'].concat(Array.prototype.slice.call(arguments)));
    } catch (_) {
      /* ignore */
    }
  }

  function ensureOverlay() {
    if (overlay) {
      return overlay;
    }
    overlay = document.createElement('div');
    overlay.id = OVERLAY_ID;
    Object.assign(overlay.style, {
      position: 'fixed',
      display: 'none',
      pointerEvents: 'none',
      zIndex: '2147483646',
      border: '2px solid #3794ff',
      background: 'rgba(55, 148, 255, 0.14)',
      borderRadius: '4px',
      boxSizing: 'border-box'
    });
    document.body.appendChild(overlay);
    return overlay;
  }

  function showOverlay(rect) {
    const el = ensureOverlay();
    el.style.display = 'block';
    el.style.left = rect.left + 'px';
    el.style.top = rect.top + 'px';
    el.style.width = rect.width + 'px';
    el.style.height = rect.height + 'px';
  }

  function hideOverlay() {
    if (overlay) {
      overlay.style.display = 'none';
    }
  }

  function setPicking(enabled) {
    picking = !!enabled;
    document.body.style.cursor = picking ? 'crosshair' : '';
    if (!picking) {
      hideOverlay();
    }
  }

  function cssEscape(value) {
    if (window.CSS && typeof window.CSS.escape === 'function') {
      return window.CSS.escape(value);
    }
    return String(value).replace(/["\\]/g, '\\$&');
  }

  function buildSelector(el) {
    if (!el || !el.tagName) {
      return '';
    }
    if (el.id) {
      return '#' + cssEscape(el.id);
    }
    const parts = [];
    let node = el;
    while (node && node.nodeType === 1 && node !== document.body) {
      let part = node.tagName.toLowerCase();
      const eeId = node.getAttribute && node.getAttribute('data-ee-id');
      if (eeId) {
        part += '[data-ee-id="' + eeId.replace(/"/g, '\\"') + '"]';
        parts.unshift(part);
        break;
      }
      if (node.classList) {
        const classes = Array.prototype.slice.call(node.classList).filter(function (c) {
          return !c.startsWith('__ee');
        });
        if (classes.length) {
          part += '.' + classes.slice(0, 2).map(cssEscape).join('.');
        }
      }
      const parent = node.parentElement;
      if (parent) {
        const siblings = Array.prototype.slice.call(parent.children).filter(function (c) {
          return c.tagName === node.tagName;
        });
        if (siblings.length > 1) {
          part += ':nth-of-type(' + (siblings.indexOf(node) + 1) + ')';
        }
      }
      parts.unshift(part);
      node = node.parentElement;
    }
    return parts.join(' > ');
  }

  function findEditableTarget(clientX, clientY) {
    const hit = document.elementFromPoint(clientX, clientY);
    if (!hit) {
      return null;
    }
    return hit.closest('[data-ee-id]') || hit;
  }

  function onPointerMove(e) {
    if (!picking) {
      return;
    }
    const target = findEditableTarget(e.clientX, e.clientY);
    if (!target) {
      hideOverlay();
      return;
    }
    showOverlay(target.getBoundingClientRect());
  }

  function onPointerDown(e) {
    if (!picking) {
      return;
    }
    const target = findEditableTarget(e.clientX, e.clientY);
    if (!target) {
      return;
    }
    e.preventDefault();
    e.stopPropagation();

    const rect = target.getBoundingClientRect();
    const cs = window.getComputedStyle(target);
    const payload = {
      type: 'picked',
      dataEeId: target.getAttribute('data-ee-id') || '',
      selector: buildSelector(target),
      tag: target.tagName.toLowerCase(),
      text: (target.textContent || '').trim().replace(/\s+/g, ' ').slice(0, 120),
      rect: {
        x: Math.round(rect.left),
        y: Math.round(rect.top),
        width: Math.round(rect.width),
        height: Math.round(rect.height)
      },
      computedStyle: {
        color: cs.color,
        backgroundColor: cs.backgroundColor,
        fontSize: cs.fontSize,
        borderRadius: cs.borderRadius,
        padding: cs.padding
      }
    };
    send(payload);
    log('picked', payload);
  }

  function applyCssVars(vars) {
    if (!vars || typeof vars !== 'object') {
      return;
    }
    Object.keys(vars).forEach(function (name) {
      if (typeof name === 'string' && name.indexOf('--') === 0) {
        document.documentElement.style.setProperty(name, String(vars[name]));
      }
    });
  }

  function applyContent(content) {
    if (!content || typeof content !== 'object') {
      return;
    }
    // The editor sends content keyed by data-ee-id (e.g. "hero-title").
    Object.keys(content).forEach(function (eeId) {
      const nodes = document.querySelectorAll('[data-ee-id="' + eeId.replace(/"/g, '\\"') + '"]');
      for (let i = 0; i < nodes.length; ++i) {
        nodes[i].textContent = String(content[eeId]);
      }
    });
  }

  function flashSelect(dataEeId) {
    if (!dataEeId) {
      return;
    }
    const el = document.querySelector('[data-ee-id="' + dataEeId.replace(/"/g, '\\"') + '"]');
    if (!el) {
      return;
    }
    el.scrollIntoView({ behavior: 'smooth', block: 'center' });
    const prevOutline = el.style.outline;
    const prevOffset = el.style.outlineOffset;
    el.style.outline = '2px solid var(--color-primary)';
    el.style.outlineOffset = '4px';
    setTimeout(function () {
      el.style.outline = prevOutline;
      el.style.outlineOffset = prevOffset;
    }, 900);
  }

  function send(obj) {
    if (ws && ws.readyState === WebSocket.OPEN) {
      ws.send(typeof obj === 'string' ? obj : JSON.stringify(obj));
      return true;
    }
    log('ws not open, dropped', obj && obj.type);
    return false;
  }

  function handleMessage(raw) {
    let msg;
    try {
      msg = JSON.parse(raw);
    } catch (_) {
      return;
    }
    if (!msg || typeof msg !== 'object') {
      return;
    }
    switch (msg.type) {
      case 'previewUpdate':
        applyCssVars(msg.cssVars);
        applyContent(msg.content);
        break;
      case 'applyCssVars':
        applyCssVars(msg.vars || msg.cssVars);
        break;
      case 'configUpdate':
        if (msg.cssVars) applyCssVars(msg.cssVars);
        if (msg.content) applyContent(msg.content);
        break;
      case 'pickMode':
        setPicking(!!msg.enabled);
        break;
      case 'select':
        flashSelect(msg.dataEeId || '');
        break;
      default:
        break;
    }
  }

  async function connect() {
    try {
      const res = await fetch('/api/session', { cache: 'no-store' });
      if (!res.ok) {
        throw new Error('session http ' + res.status);
      }
      const session = await res.json();
      const proto = location.protocol === 'https:' ? 'wss:' : 'ws:';
      const url = proto + '//' + location.host + (session.wsPath || '/ws')
        + '?role=preview&token=' + encodeURIComponent(session.token);
      ws = new WebSocket(url);
      ws.addEventListener('open', function () {
        log('connected');
        send({ type: 'ready', url: location.href, framework: 'static-html' });
      });
      ws.addEventListener('message', function (ev) {
        handleMessage(ev.data);
      });
      ws.addEventListener('close', function () {
        ws = null;
        if (reconnectTimer) {
          clearTimeout(reconnectTimer);
        }
        reconnectTimer = setTimeout(connect, 1200);
      });
      ws.addEventListener('error', function () {});
    } catch (err) {
      log('connect failed:', err && err.message ? err.message : err);
      if (reconnectTimer) {
        clearTimeout(reconnectTimer);
      }
      reconnectTimer = setTimeout(connect, 2000);
    }
  }

  document.addEventListener('pointermove', onPointerMove, true);
  document.addEventListener('pointerdown', onPointerDown, true);
  document.addEventListener('click', function (e) {
    if (picking) {
      e.preventDefault();
      e.stopPropagation();
    }
  }, true);

  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', connect);
  } else {
    connect();
  }
})();
