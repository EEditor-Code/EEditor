/* EEditor Web JS bridge (editor side).
 *
 * Loads /api/schema + /api/config from the local WebDaemon, pushes them into the
 * C++ WebConfigModel via eeWebOnMessage, and relays WebSocket messages between
 * the daemon and C++.
 *
 * Exposes window.EEWebBridge.send(json) / reload() / reconnect() for C++ (EM_JS).
 */
(function () {
  'use strict';

  const bridgeState = {
    ws: null,
    connecting: false,
    retryTimer: null,
    runtimeReady: false,
    pendingToCpp: [],
    pendingToDaemon: []
  };

  function log() {
    try {
      console.log.apply(console, ['[EEditor web bridge]'].concat(Array.prototype.slice.call(arguments)));
    } catch (_) {
      /* ignore */
    }
  }

  function callCpp(text) {
    if (!bridgeState.runtimeReady || !window.Module) {
      bridgeState.pendingToCpp.push(text);
      return false;
    }
    try {
      if (typeof Module.ccall === 'function') {
        Module.ccall('eeWebOnMessage', null, ['string'], [text]);
        return true;
      }
      if (typeof Module._eeWebOnMessage === 'function') {
        // ccall is not exported; fallback is not available without a malloc helper.
        log('ccall unavailable; cannot deliver message to C++');
        return false;
      }
    } catch (err) {
      console.error('[EEditor web bridge] eeWebOnMessage failed:', err);
    }
    return false;
  }

  function flushPending() {
    while (bridgeState.pendingToCpp.length > 0) {
      const text = bridgeState.pendingToCpp.shift();
      if (!callCpp(text)) {
        bridgeState.pendingToCpp.unshift(text);
        break;
      }
    }
  }

  function sendToCpp(objOrString) {
    const text = typeof objOrString === 'string' ? objOrString : JSON.stringify(objOrString);
    return callCpp(text);
  }

  async function fetchJson(url) {
    const res = await fetch(url, { cache: 'no-store' });
    if (!res.ok) {
      throw new Error(url + ' -> HTTP ' + res.status);
    }
    return res.json();
  }

  async function loadSchemaAndConfig() {
    const results = await Promise.all([fetchJson('/api/schema'), fetchJson('/api/config')]);
    return { schema: results[0], config: results[1] };
  }

  function connectWs(session) {
    if (bridgeState.ws
        && (bridgeState.ws.readyState === WebSocket.OPEN
            || bridgeState.ws.readyState === WebSocket.CONNECTING)) {
      return;
    }
    const proto = location.protocol === 'https:' ? 'wss:' : 'ws:';
    const url = proto + '//' + location.host + (session.wsPath || '/ws')
      + '?role=editor&token=' + encodeURIComponent(session.token);
    const ws = new WebSocket(url);
    bridgeState.ws = ws;
    ws.addEventListener('open', function () {
      log('WebSocket connected');
      while (bridgeState.pendingToDaemon.length > 0) {
        const queued = bridgeState.pendingToDaemon.shift();
        try {
          ws.send(queued);
        } catch (err) {
          log('failed to flush queued message:', err);
          break;
        }
      }
    });
    ws.addEventListener('message', function (event) {
      // Relay every daemon message (init/state/picked/applyResult/ready/error) to C++.
      sendToCpp(event.data);
    });
    ws.addEventListener('close', function () {
      bridgeState.ws = null;
      if (bridgeState.retryTimer) {
        clearTimeout(bridgeState.retryTimer);
      }
      bridgeState.retryTimer = setTimeout(bootstrap, 1200);
    });
    ws.addEventListener('error', function () {});
  }

  async function bootstrap() {
    if (bridgeState.connecting) {
      return;
    }
    bridgeState.connecting = true;
    try {
      const session = await fetchJson('/api/session');
      const data = await loadSchemaAndConfig();
      sendToCpp({ type: 'init', schema: data.schema, config: data.config });
      connectWs(session);
    } catch (err) {
      log('bootstrap failed:', err && err.message ? err.message : err);
      if (bridgeState.retryTimer) {
        clearTimeout(bridgeState.retryTimer);
      }
      bridgeState.retryTimer = setTimeout(bootstrap, 1500);
    } finally {
      bridgeState.connecting = false;
    }
  }

  async function reload() {
    try {
      const data = await loadSchemaAndConfig();
      sendToCpp({ type: 'init', schema: data.schema, config: data.config });
      log('schema/config reloaded');
    } catch (err) {
      log('reload failed:', err && err.message ? err.message : err);
    }
  }

  window.EEWebBridge = {
    send: function (text) {
      if (bridgeState.ws && bridgeState.ws.readyState === WebSocket.OPEN) {
        bridgeState.ws.send(text);
        return true;
      }
      // Queue messages until the WebSocket is open (e.g. the initial previewUpdate).
      bridgeState.pendingToDaemon.push(text);
      return false;
    },
    reload: reload,
    reconnect: bootstrap
  };

  function markRuntimeReady() {
    if (bridgeState.runtimeReady) {
      return;
    }
    bridgeState.runtimeReady = true;
    flushPending();
    bootstrap();
  }

  function boot() {
    const Module = window.Module;
    if (!Module) {
      setTimeout(boot, 50);
      return;
    }
    if (Module.calledRun) {
      markRuntimeReady();
      return;
    }
    const previous = Module.onRuntimeInitialized;
    let started = false;
    Module.onRuntimeInitialized = function () {
      if (typeof previous === 'function') {
        previous();
      }
      if (!started) {
        started = true;
        markRuntimeReady();
      }
    };
    // Fallback in case the runtime finished initializing before we hooked it.
    const poll = setInterval(function () {
      if (!started && Module.calledRun) {
        started = true;
        clearInterval(poll);
        markRuntimeReady();
      }
    }, 60);
  }

  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', boot);
  } else {
    boot();
  }
})();
