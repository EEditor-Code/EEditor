/* Apply editable content from content/home.json on load (keeps reload persistent). */
(function () {
  'use strict';

  function applyContent(content) {
    if (!content || typeof content !== 'object') {
      return;
    }
    document.querySelectorAll('[data-ee-key]').forEach(function (el) {
      const key = el.getAttribute('data-ee-key');
      if (key && Object.prototype.hasOwnProperty.call(content, key)) {
        el.textContent = String(content[key]);
      }
    });
  }

  async function init() {
    try {
      const res = await fetch('content/home.json', { cache: 'no-store' });
      if (!res.ok) {
        return;
      }
      applyContent(await res.json());
    } catch (err) {
      // Opened via file:// or content missing — keep the static HTML defaults.
      console.warn('[Nova] content/home.json not loaded:', err && err.message ? err.message : err);
    }
  }

  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', init);
  } else {
    init();
  }
})();
