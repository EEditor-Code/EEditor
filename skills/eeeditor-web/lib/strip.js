'use strict';

/**
 * Remove EEditor editing traces from a publish target (or source directory).
 *
 *   strip --project <dir> [--dry-run]
 *   strip --dist <dir>    [--dry-run]
 *   strip --check --project <dir> / --check --dist <dir>
 *
 * Removes:
 *  - <script> tags for the preview bridge / __eeeditor__ runtime
 *  - HTML comments mentioning the preview bridge
 *  - data-ee-id editor anchor attributes
 *  - eeeditor.schema.json / eeeditor.config.json / eeeditor-preview-bridge.js
 *  - "Generated from eeeditor.config.json" comment in tokens.css
 *
 * Keeps production content: tokens.css, content/home.json, content-loader.js,
 * data-ee-key content bindings (these are part of the page's content system).
 */

const fs = require('fs');
const path = require('path');

const SKIP_DIRS = new Set(['node_modules', '.git']);
const TEXT_EXTS = new Set(['.html', '.htm', '.js', '.mjs', '.css', '.json', '.svg', '.txt']);
const CHECK_PATTERNS = [
  { label: 'data-ee-id marker', re: /data-ee-id\s*=/i },
  { label: 'preview bridge reference', re: /eeeditor-preview-bridge/i },
  { label: '__eeeditor__ runtime path', re: /__eeeditor__/i },
  { label: 'eeeditor schema/config reference', re: /eeeditor\.(?:schema|config)\.json/i },
  { label: 'eeeditor-web bootstrap reference', re: /eeeditor-web/i }
];
const TRACE_FILES = new Set([
  'eeeditor.schema.json',
  'eeeditor.config.json',
  'eeeditor-preview-bridge.js'
]);

function walk(dir, out) {
  const results = out || [];
  let entries = [];
  try {
    entries = fs.readdirSync(dir, { withFileTypes: true });
  } catch (_) {
    return results;
  }
  for (const entry of entries) {
    if (entry.isDirectory()) {
      if (SKIP_DIRS.has(entry.name)) {
        continue;
      }
      walk(path.join(dir, entry.name), results);
    } else if (entry.isFile()) {
      results.push(path.join(dir, entry.name));
    }
  }
  return results;
}

function isTextFile(file) {
  return TEXT_EXTS.has(path.extname(file).toLowerCase());
}

function stripHtml(html) {
  let out = html;
  // bridge script tags (src based and inline)
  out = out.replace(/<script\b[^>]*src=["'][^"']*(?:eeeditor-preview-bridge|__eeeditor__)[^"']*["'][^>]*>\s*<\/script>\s*/gi, '');
  out = out.replace(/<script\b[^>]*>[\s\S]*?__eeeditor__[\s\S]*?<\/script>\s*/gi, '');
  // html comments about the preview bridge / eeeditor
  out = out.replace(/<!--[\s\S]*?(?:eeeditor|preview bridge)[\s\S]*?-->\s*/gi, '');
  // editor-only anchor attributes
  out = out.replace(/\sdata-ee-id\s*=\s*["'][^"']*["']/gi, '');
  return out;
}

function stripCss(css) {
  return css.replace(/Generated from eeeditor\.config\.json/gi, 'Generated design tokens');
}

function checkTarget(targetDir) {
  const root = path.resolve(targetDir);
  const matches = [];
  if (!fs.existsSync(root)) {
    return { ok: false, targetDir: root, matches: [{ file: root, line: 0, reason: 'target directory not found' }] };
  }
  const files = walk(root);
  for (const file of files) {
    const base = path.basename(file);
    if (TRACE_FILES.has(base)) {
      matches.push({ file, line: 0, reason: 'editor file still present' });
      continue;
    }
    if (!isTextFile(file)) {
      continue;
    }
    let text;
    try {
      text = fs.readFileSync(file, 'utf8');
    } catch (_) {
      continue;
    }
    const lines = text.split(/\r?\n/);
    for (let i = 0; i < lines.length; ++i) {
      for (const pattern of CHECK_PATTERNS) {
        if (pattern.re.test(lines[i])) {
          matches.push({ file, line: i + 1, reason: pattern.label, text: lines[i].trim().slice(0, 160) });
          break;
        }
      }
    }
  }
  return { ok: matches.length === 0, targetDir: root, matches };
}

function stripTarget(targetDir, options) {
  const opts = options || {};
  const root = path.resolve(targetDir);
  const changed = [];
  const deleted = [];
  if (!fs.existsSync(root)) {
    throw new Error(`strip target not found: ${root}`);
  }
  const files = walk(root);
  for (const file of files) {
    const base = path.basename(file);
    if (TRACE_FILES.has(base)) {
      if (!opts.dryRun) {
        fs.unlinkSync(file);
      }
      deleted.push(file);
      continue;
    }
    const ext = path.extname(file).toLowerCase();
    if (ext !== '.html' && ext !== '.htm' && ext !== '.css') {
      continue;
    }
    let text;
    try {
      text = fs.readFileSync(file, 'utf8');
    } catch (_) {
      continue;
    }
    let next = text;
    if (ext === '.html' || ext === '.htm') {
      next = stripHtml(text);
    } else if (ext === '.css') {
      next = stripCss(text);
    }
    if (next !== text) {
      if (!opts.dryRun) {
        fs.writeFileSync(file, next, 'utf8');
      }
      changed.push(file);
    }
  }
  return { targetDir: root, changed, deleted, dryRun: !!opts.dryRun };
}

module.exports = { stripTarget, checkTarget };
