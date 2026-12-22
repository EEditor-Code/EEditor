'use strict';

/**
 * Static HTML/CSS project scanner + init.
 *
 * - extracts editable CSS variables (:root) -> schema token params + tokens.css
 * - injects data-ee-id / data-ee-key on headings, buttons, badge/subtitle text
 *   -> schema content params + content/home.json (+ content-loader.js if needed)
 * - preserves existing eeeditor.schema.json / eeeditor.config.json params & values
 */

const fs = require('fs');
const path = require('path');

const HEX_COLOR_RE = /^#(?:[0-9a-fA-F]{3}|[0-9a-fA-F]{6}|[0-9a-fA-F]{8})$/;
const LENGTH_RE = /^(-?\d+(?:\.\d+)?)(px|rem|em|%|vh|vw|vmin|vmax|pt|ch|ex)$/i;
const NUMBER_RE = /^-?\d+(?:\.\d+)?$/;
const SKIP_DIRS = new Set(['node_modules', '.git', 'dist', 'build', 'build_wasm', '.cache']);

function readIfExists(file) {
  try {
    return fs.readFileSync(file, 'utf8');
  } catch (_) {
    return null;
  }
}

function writeIfChanged(file, content, changed) {
  const previous = readIfExists(file);
  if (previous === content) {
    return false;
  }
  fs.mkdirSync(path.dirname(file), { recursive: true });
  fs.writeFileSync(file, content, 'utf8');
  if (changed) {
    changed.push(file);
  }
  return true;
}

function readJsonIfExists(file) {
  const text = readIfExists(file);
  if (text == null) {
    return null;
  }
  try {
    return JSON.parse(text);
  } catch (_) {
    return null;
  }
}

function walkFiles(dir, extensions, out) {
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
      walkFiles(path.join(dir, entry.name), extensions, results);
    } else if (entry.isFile()) {
      const ext = path.extname(entry.name).toLowerCase();
      if (!extensions || extensions.indexOf(ext) >= 0) {
        results.push(path.join(dir, entry.name));
      }
    }
  }
  return results;
}

function humanize(name) {
  const base = String(name || '').replace(/^--/, '').replace(/[-_]+/g, ' ').trim();
  return base.split(/\s+/).filter(Boolean).map(function (word) {
    return word.charAt(0).toUpperCase() + word.slice(1);
  }).join(' ');
}

function groupForVar(varName) {
  const n = String(varName || '').replace(/^--/, '').toLowerCase();
  if (/color|colour|bg|background|accent|primary|surface|muted|text|border-color/.test(n)
      && !/size|align|display/.test(n)) {
    return 'Colors';
  }
  if (/font|type|heading|title/.test(n)) {
    return 'Typography';
  }
  if (/radius|round/.test(n)) {
    return 'Shape';
  }
  if (/space|padding|margin|gap/.test(n)) {
    return 'Spacing';
  }
  if (/width|container|layout|max/.test(n)) {
    return 'Layout';
  }
  return 'Tokens';
}

function classifyTokenValue(value) {
  const v = String(value || '').trim();
  if (HEX_COLOR_RE.test(v)) {
    return { type: 'color', unit: '' };
  }
  const lm = v.match(LENGTH_RE);
  if (lm) {
    return { type: 'length', unit: lm[2] };
  }
  if (NUMBER_RE.test(v)) {
    return { type: 'number', unit: '' };
  }
  return null;
}

function formatTokenValue(param, value) {
  switch (param.type) {
    case 'color':
    case 'enum':
    case 'text':
      return String(value);
    case 'length':
    case 'number': {
      const num = Number(value);
      const text = Number.isFinite(num)
        ? (Number.isInteger(num) ? String(num) : String(Number(num.toFixed(4))))
        : String(value);
      return text + (param.unit || '');
    }
    case 'bool':
      return value ? (param.trueValue !== undefined ? String(param.trueValue) : '1')
        : (param.falseValue !== undefined ? String(param.falseValue) : '0');
    default:
      return String(value);
  }
}

function generateTokensCss(params, values) {
  const lines = ['/* Generated from eeeditor.config.json — do not edit by hand. */', ':root {'];
  for (const param of params) {
    if (!param.binding || param.binding.kind !== 'token' || !param.binding.cssVar) {
      continue;
    }
    const value = Object.prototype.hasOwnProperty.call(values, param.id)
      ? values[param.id] : param.default;
    lines.push(`  ${param.binding.cssVar}: ${formatTokenValue(param, value)};`);
  }
  lines.push('}');
  lines.push('');
  return lines.join('\n');
}

function collectCssVars(projectDir, htmlFiles) {
  const vars = new Map();
  const cssFiles = walkFiles(projectDir, ['.css'], []);
  // tokens.css takes precedence (it is the generated editable layer)
  const ordered = cssFiles.slice().sort(function (a, b) {
    const aTok = path.basename(a).toLowerCase() === 'tokens.css';
    const bTok = path.basename(b).toLowerCase() === 'tokens.css';
    if (aTok !== bTok) return aTok ? -1 : 1;
    return a.localeCompare(b);
  });

  function addBlock(block) {
    const re = /(--[A-Za-z0-9_-]+)\s*:\s*([^;}]+)/g;
    let m;
    while ((m = re.exec(block)) !== null) {
      const name = m[1];
      const value = m[2].trim();
      if (!vars.has(name)) {
        vars.set(name, value);
      }
    }
  }

  for (const file of ordered) {
    const text = readIfExists(file) || '';
    const rootRe = /:root\s*\{([\s\S]*?)\}/gi;
    let m;
    while ((m = rootRe.exec(text)) !== null) {
      addBlock(m[1]);
    }
  }
  for (const html of htmlFiles) {
    const styleRe = /<style[^>]*>([\s\S]*?)<\/style>/gi;
    let m;
    while ((m = styleRe.exec(html)) !== null) {
      const rootRe = /:root\s*\{([\s\S]*?)\}/gi;
      let rm;
      while ((rm = rootRe.exec(m[1])) !== null) {
        addBlock(rm[1]);
      }
    }
  }
  return vars;
}

function decodeEntities(text) {
  return String(text)
    .replace(/&nbsp;/g, ' ')
    .replace(/&amp;/g, '&')
    .replace(/&lt;/g, '<')
    .replace(/&gt;/g, '>')
    .replace(/&quot;/g, '"')
    .replace(/&#39;/g, "'");
}

function attrValue(attrs, name) {
  const re = new RegExp('\\b' + name + '\\s*=\\s*["\']([^"\']*)["\']', 'i');
  const m = re.exec(attrs || '');
  return m ? m[1] : null;
}

function sanitizeId(text) {
  return String(text || '').trim().toLowerCase()
    .replace(/[^a-z0-9]+/g, '-')
    .replace(/^-+|-+$/g, '');
}

function labelForTag(tag, index) {
  const names = {
    h1: 'Heading 1',
    h2: 'Heading 2',
    h3: 'Heading 3',
    button: 'Button',
    a: 'Button',
    span: 'Badge',
    p: 'Text'
  };
  const base = names[tag] || 'Text';
  return `${base} ${index}`;
}

function ensureCssLink(html, href) {
  const exists = new RegExp('<link[^>]+href=["\'][^"\']*tokens\\.css["\']', 'i').test(html);
  if (exists) {
    return html;
  }
  const tag = `  <link rel="stylesheet" href="${href}">\n`;
  if (/<\/head>/i.test(html)) {
    return html.replace(/<\/head>/i, `${tag}</head>`);
  }
  if (/<body[^>]*>/i.test(html)) {
    return html.replace(/<body[^>]*>/i, (m) => `${m}\n${tag}`);
  }
  return tag + html;
}

function ensureLoaderScript(html, src) {
  if (new RegExp(`<script[^>]+src=["\'][^"\']*${src.replace(/[.*+?^${}()|[\]\\]/g, '\\$&')}["\']`, 'i').test(html)) {
    return html;
  }
  const tag = `  <script src="${src}" defer></script>\n`;
  if (/<\/body>/i.test(html)) {
    return html.replace(/<\/body>/i, `${tag}</body>`);
  }
  return html + '\n' + tag;
}

function initProject(projectDir, options) {
  const opts = options || {};
  const root = path.resolve(projectDir || '.');
  const changed = [];

  if (!fs.existsSync(root)) {
    throw new Error(`project directory not found: ${root}`);
  }

  // entry html
  let entryRel = 'index.html';
  if (!fs.existsSync(path.join(root, entryRel))) {
    const htmlFiles = walkFiles(root, ['.html'], []);
    if (htmlFiles.length === 0) {
      throw new Error(`no HTML file found in ${root}`);
    }
    entryRel = path.relative(root, htmlFiles[0]).split(path.sep).join('/');
  }
  const entryAbs = path.join(root, entryRel);
  const entryDir = path.dirname(entryAbs);
  let html = readIfExists(entryAbs) || '';

  const schemaPath = path.join(root, 'eeeditor.schema.json');
  const configPath = path.join(root, 'eeeditor.config.json');
  const tokensPath = path.join(root, 'tokens.css');
  const contentDir = path.join(root, 'content');
  const contentPath = path.join(contentDir, 'home.json');

  const existingSchema = readJsonIfExists(schemaPath);
  const existingConfig = readJsonIfExists(configPath);
  const existingParams = existingSchema && Array.isArray(existingSchema.params)
    ? JSON.parse(JSON.stringify(existingSchema.params)) : [];
  const existingValues = existingConfig && existingConfig.values ? existingConfig.values : {};

  const byCssVar = new Map();
  const byDataEeId = new Map();
  const byContentKey = new Map();
  const ids = new Set();
  for (const param of existingParams) {
    ids.add(param.id);
    if (param.binding && param.binding.kind === 'token' && param.binding.cssVar) {
      byCssVar.set(param.binding.cssVar, param);
    }
    if (param.binding && param.binding.kind === 'content') {
      if (param.binding.dataEeId) byDataEeId.set(param.binding.dataEeId, param);
      if (param.binding.contentKey) byContentKey.set(param.binding.contentKey, param);
    }
  }

  const newParams = [];
  const addedTokens = [];
  const addedContent = [];

  // ---------- 1. CSS variables -> token params ----------
  const cssVars = collectCssVars(root, [html]);
  for (const [varName, rawValue] of cssVars.entries()) {
    const classified = classifyTokenValue(rawValue);
    if (!classified) {
      continue;
    }
    if (byCssVar.has(varName)) {
      continue; // existing schema definition preserved
    }
    const slug = sanitizeId(varName.replace(/^--/, '')) || 'token';
    let id = `token.${slug}`;
    let suffix = 2;
    while (ids.has(id)) {
      id = `token.${slug}-${suffix++}`;
    }
    ids.add(id);
    let defaultValue = rawValue.trim();
    if (classified.type === 'length') {
      const lm = rawValue.trim().match(LENGTH_RE);
      if (lm) {
        defaultValue = Number(lm[1]);
      }
    } else if (classified.type === 'number') {
      defaultValue = Number(rawValue.trim());
    }
    const param = {
      id,
      label: humanize(varName),
      group: groupForVar(varName),
      type: classified.type,
      binding: { kind: 'token', cssVar: varName },
      default: defaultValue,
      description: `CSS variable ${varName}`
    };
    if (classified.type === 'length' && classified.unit) {
      param.unit = classified.unit;
    }
    newParams.push(param);
    byCssVar.set(varName, param);
    addedTokens.push(param.id);
  }

  // ---------- 2. HTML editable elements -> content params + markers ----------
  const tagCounters = {};
  const usedEeIds = new Set();
  const contentLoaderNeeded = !hasContentLoader(html, root);

  const elementRe = /<(h1|h2|h3|button|a|span|p)(\s[^>]*)?>([\s\S]*?)<\/\1>/gi;
  let match;
  while ((match = elementRe.exec(html)) !== null) {
    const full = match[0];
    const tag = match[1].toLowerCase();
    const attrs = match[2] || '';
    const inner = match[3] || '';
    const innerWithoutTags = inner.replace(/<[^>]*>/g, '').trim();
    if (!innerWithoutTags) {
      continue;
    }
    if (/<(svg|img|input|path|circle|rect|line|use)\b/i.test(inner)) {
      continue;
    }
    if (/<[a-zA-Z]/.test(inner)) {
      continue; // skip nested markup, keep the HTML rewrite conservative
    }

    const clsMatch = /\bclass\s*=\s*["']([^"']*)["']/i.exec(attrs);
    const cls = clsMatch ? clsMatch[1].toLowerCase() : '';
    const existingEeId = attrValue(attrs, 'data-ee-id');
    const existingEeKey = attrValue(attrs, 'data-ee-key');
    const existingIdAttr = attrValue(attrs, 'id');
    const hasMarker = Boolean(existingEeId || existingEeKey);

    let select = hasMarker;
    if (tag === 'h1' || tag === 'h2' || tag === 'h3' || tag === 'button') {
      select = true;
    } else if (tag === 'a') {
      select = hasMarker || /\bbtn\b|button/i.test(cls);
    } else if (tag === 'span') {
      select = hasMarker || /badge|tag|pill|eyebrow/i.test(cls);
    } else if (tag === 'p') {
      select = hasMarker || /subtitle|lead|tagline|desc|caption/i.test(cls);
    }
    if (!select) {
      continue;
    }

    const text = decodeEntities(innerWithoutTags.replace(/\s+/g, ' ').trim());
    if (!text) {
      continue;
    }

    tagCounters[tag] = (tagCounters[tag] || 0) + 1;
    let eeId = existingEeId || (existingIdAttr ? sanitizeId(existingIdAttr) : '');
    if (!eeId) {
      eeId = `${tag}-${tagCounters[tag]}`;
    }
    let uniqueEeId = eeId;
    let n = 2;
    while (usedEeIds.has(uniqueEeId)) {
      uniqueEeId = `${eeId}-${n++}`;
    }
    usedEeIds.add(uniqueEeId);
    eeId = uniqueEeId;

    const contentKey = existingEeKey || `content.${eeId}`;
    const existingParam = byDataEeId.get(eeId) || byContentKey.get(contentKey);

    if (!existingParam) {
      const slug = sanitizeId(eeId) || `${tag}-${tagCounters[tag]}`;
      let id = `text.${slug}`;
      let s = 2;
      while (ids.has(id)) {
        id = `text.${slug}-${s++}`;
      }
      ids.add(id);
      const param = {
        id,
        label: labelForTag(tag, tagCounters[tag]),
        group: 'Content',
        type: 'text',
        binding: { kind: 'content', contentKey, dataEeId: eeId },
        default: text,
        description: `Editable text from <${tag}> element`
      };
      newParams.push(param);
      byDataEeId.set(eeId, param);
      byContentKey.set(contentKey, param);
      addedContent.push(param.id);
    }

    // Inject markers into the opening tag when missing.
    let openTag = full.slice(0, full.length - inner.length - `</${match[1]}>`.length);
    let attrsToAdd = '';
    if (!existingEeId) {
      attrsToAdd += ` data-ee-id="${eeId}"`;
    }
    if (!existingEeKey) {
      attrsToAdd += ` data-ee-key="${contentKey}"`;
    }
    if (attrsToAdd) {
      openTag = openTag.replace(/\s*\/?>$/, (tail) => `${attrsToAdd}${tail}`);
      const replacement = openTag + inner + `</${match[1]}>`;
      // replace this occurrence (first exact match from current index is fine)
      const idx = html.indexOf(full, match.index);
      if (idx >= 0) {
        html = html.slice(0, idx) + replacement + html.slice(idx + full.length);
        elementRe.lastIndex = idx + replacement.length;
      }
    }
  }

  // ---------- 3. merge params + config ----------
  const params = existingParams.concat(newParams);
  const values = {};
  for (const param of params) {
    if (Object.prototype.hasOwnProperty.call(existingValues, param.id)) {
      values[param.id] = existingValues[param.id];
    } else if (param.id && Object.prototype.hasOwnProperty.call(existingValues, param.id) === false) {
      values[param.id] = param.default;
    }
  }
  // Include values for existing params not in schema? keep only schema params
  const projectName = (existingSchema && existingSchema.project)
    || (function () {
      const titleMatch = /<title[^>]*>([\s\S]*?)<\/title>/i.exec(html);
      return titleMatch ? decodeEntities(titleMatch[1].trim()) : path.basename(root);
    })();

  const schema = {
    version: 1,
    project: projectName,
    entry: entryRel,
    description: (existingSchema && existingSchema.description)
      || 'Editable parameters generated by eeeditor-web init.',
    params
  };
  const config = { version: 1, values };

  // tokens.css link + loader script
  const tokensHref = path.relative(entryDir, tokensPath).split(path.sep).join('/') || 'tokens.css';
  html = ensureCssLink(html, tokensHref);

  let loaderPath = null;
  if (contentLoaderNeeded) {
    const loaderSrc = path.relative(entryDir, path.join(root, 'content-loader.js')).split(path.sep).join('/') || 'content-loader.js';
    html = ensureLoaderScript(html, loaderSrc);
    loaderPath = path.join(root, 'content-loader.js');
  }

  writeIfChanged(schemaPath, `${JSON.stringify(schema, null, 2)}\n`, changed);
  writeIfChanged(configPath, `${JSON.stringify(config, null, 2)}\n`, changed);
  writeIfChanged(tokensPath, generateTokensCss(params, values), changed);
  writeIfChanged(contentPath, `${JSON.stringify(collectContent(values, params), null, 2)}\n`, changed);
  if (loaderPath) {
    writeIfChanged(loaderPath, CONTENT_LOADER_JS, changed);
  }
  writeIfChanged(entryAbs, html, changed);

  return {
    projectDir: root,
    entry: entryRel,
    schemaPath,
    configPath,
    tokensPath,
    contentPath,
    loaderPath,
    projectName,
    paramCount: params.length,
    addedTokens,
    addedContent,
    changedFiles: changed
  };
}

function collectContent(values, params) {
  const content = {};
  for (const param of params) {
    if (param.binding && param.binding.kind === 'content' && param.binding.contentKey) {
      const value = Object.prototype.hasOwnProperty.call(values, param.id)
        ? values[param.id] : param.default;
      content[param.binding.contentKey] = String(value == null ? '' : value);
    }
  }
  return content;
}

function hasContentLoader(html, root) {
  if (/content-loader\.js/i.test(html) && fs.existsSync(path.join(root, 'content-loader.js'))) {
    return true;
  }
  const jsFiles = walkFiles(root, ['.js'], []);
  for (const file of jsFiles) {
    const text = readIfExists(file) || '';
    if (text.indexOf('content/home.json') >= 0) {
      return true;
    }
  }
  return false;
}

const CONTENT_LOADER_JS = `/* Hydrate editable content from content/home.json. */
(function () {
  'use strict';
  function apply(content) {
    if (!content || typeof content !== 'object') {
      return;
    }
    document.querySelectorAll('[data-ee-key]').forEach(function (el) {
      var key = el.getAttribute('data-ee-key');
      if (key && Object.prototype.hasOwnProperty.call(content, key)) {
        el.textContent = String(content[key]);
      }
    });
  }
  function init() {
    fetch('content/home.json', { cache: 'no-store' })
      .then(function (res) { return res.ok ? res.json() : null; })
      .then(apply)
      .catch(function () { /* keep static HTML defaults */ });
  }
  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', init);
  } else {
    init();
  }
})();
`;

module.exports = { initProject };
