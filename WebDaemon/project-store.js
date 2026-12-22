'use strict';

/**
 * ProjectStore: owns Project/eeeditor.schema.json + eeeditor.config.json.
 * Validates config values against the schema and regenerates derived files
 * (tokens.css + content/home.json) on apply.
 */

const fs = require('fs');
const path = require('path');

const HEX_COLOR_RE = /^#(?:[0-9a-fA-F]{3}|[0-9a-fA-F]{6}|[0-9a-fA-F]{8})$/;

function writeIfChanged(filePath, content) {
  try {
    if (fs.existsSync(filePath) && fs.readFileSync(filePath, 'utf8') === content) {
      return false;
    }
  } catch (_) {
    /* fallthrough to write */
  }
  fs.mkdirSync(path.dirname(filePath), { recursive: true });
  fs.writeFileSync(filePath, content, 'utf8');
  return true;
}

function formatNumber(value) {
  if (!Number.isFinite(value)) {
    return String(value);
  }
  if (Number.isInteger(value)) {
    return String(value);
  }
  return String(Number(value.toFixed(4)));
}

class ProjectStore {
  constructor(projectDir) {
    this.projectDir = path.resolve(projectDir);
    this.schemaPath = path.join(this.projectDir, 'eeeditor.schema.json');
    this.configPath = path.join(this.projectDir, 'eeeditor.config.json');
    this.tokensPath = path.join(this.projectDir, 'tokens.css');
    this.contentPath = path.join(this.projectDir, 'content', 'home.json');
    this.schema = null;
    this.config = null;
    this.paramById = new Map();
  }

  readJson(filePath) {
    return JSON.parse(fs.readFileSync(filePath, 'utf8'));
  }

  loadSchema() {
    this.schema = this.readJson(this.schemaPath);
    this.paramById = new Map();
    const params = Array.isArray(this.schema.params) ? this.schema.params : [];
    for (const param of params) {
      this.paramById.set(param.id, param);
    }
    return this.schema;
  }

  getSchema() {
    if (!this.schema) {
      this.loadSchema();
    }
    return this.schema;
  }

  getParams() {
    this.getSchema();
    return Array.isArray(this.schema.params) ? this.schema.params : [];
  }

  getConfig() {
    if (!this.config) {
      this.config = this.readJson(this.configPath);
      if (!this.config.values || typeof this.config.values !== 'object') {
        this.config = { version: 1, values: {} };
      }
    }
    return this.config;
  }

  /** Build { [id]: value } with schema defaults filled in. */
  resolveValues(rawValues) {
    const params = this.getParams();
    const current = this.getConfig().values || {};
    const input = rawValues && typeof rawValues === 'object' ? rawValues : {};
    const values = {};
    for (const param of params) {
      if (Object.prototype.hasOwnProperty.call(input, param.id)) {
        values[param.id] = input[param.id];
      } else if (Object.prototype.hasOwnProperty.call(current, param.id)) {
        values[param.id] = current[param.id];
      } else {
        values[param.id] = param.default;
      }
    }
    return values;
  }

  validateValues(values) {
    const params = this.getParams();
    const errors = [];
    const normalized = {};
    for (const param of params) {
      const value = values[param.id];
      switch (param.type) {
        case 'color': {
          if (typeof value !== 'string' || !HEX_COLOR_RE.test(value)) {
            errors.push(`${param.id}: expected #RGB/#RRGGBB/#RRGGBBAA color`);
            break;
          }
          normalized[param.id] = value;
          break;
        }
        case 'int': {
          const num = typeof value === 'number' ? value : Number(value);
          if (!Number.isFinite(num)) {
            errors.push(`${param.id}: expected integer`);
            break;
          }
          let clamped = Math.round(num);
          if (typeof param.min === 'number' && clamped < param.min) clamped = param.min;
          if (typeof param.max === 'number' && clamped > param.max) clamped = param.max;
          normalized[param.id] = clamped;
          break;
        }
        case 'length':
        case 'number': {
          const num = typeof value === 'number' ? value : Number(value);
          if (!Number.isFinite(num)) {
            errors.push(`${param.id}: expected number`);
            break;
          }
          let clamped = num;
          if (typeof param.min === 'number' && clamped < param.min) clamped = param.min;
          if (typeof param.max === 'number' && clamped > param.max) clamped = param.max;
          normalized[param.id] = clamped;
          break;
        }
        case 'enum': {
          const options = Array.isArray(param.options) ? param.options : [];
          const ok = options.some((opt) => opt.value === value);
          if (!ok) {
            errors.push(`${param.id}: expected one of [${options.map((o) => o.value).join(', ')}]`);
            break;
          }
          normalized[param.id] = value;
          break;
        }
        case 'bool': {
          if (typeof value !== 'boolean') {
            errors.push(`${param.id}: expected boolean`);
            break;
          }
          normalized[param.id] = value;
          break;
        }
        case 'text':
        default: {
          if (typeof value !== 'string') {
            errors.push(`${param.id}: expected string`);
            break;
          }
          normalized[param.id] = value;
          break;
        }
      }
    }
    for (const key of Object.keys(values)) {
      if (!this.paramById.has(key)) {
        errors.push(`unknown parameter: ${key}`);
      }
    }
    return { errors, normalized };
  }

  formatTokenValue(param, value) {
    switch (param.type) {
      case 'color':
      case 'enum':
      case 'text':
        return String(value);
      case 'int':
        return `${Math.round(Number(value))}${param.unit || ''}`;
      case 'length':
      case 'number':
        return `${formatNumber(value)}${param.unit || ''}`;
      case 'bool':
        return value ? (param.trueValue !== undefined ? String(param.trueValue) : '1')
          : (param.falseValue !== undefined ? String(param.falseValue) : '0');
      default:
        return String(value);
    }
  }

  generateTokensCss(values) {
    const lines = ['/* Generated from eeeditor.config.json — do not edit by hand. */', ':root {'];
    for (const param of this.getParams()) {
      if (!param.binding || param.binding.kind !== 'token' || !param.binding.cssVar) {
        continue;
      }
      const cssValue = this.formatTokenValue(param, values[param.id]);
      lines.push(`  ${param.binding.cssVar}: ${cssValue};`);
    }
    lines.push('}');
    lines.push('');
    return lines.join('\n');
  }

  collectContent(values) {
    const content = {};
    for (const param of this.getParams()) {
      if (param.binding && param.binding.kind === 'content' && param.binding.contentKey) {
        content[param.binding.contentKey] = String(values[param.id] ?? '');
      }
    }
    return content;
  }

  generateContentJson(values) {
    return `${JSON.stringify(this.collectContent(values), null, 2)}\n`;
  }

  /** Re-generate derived files from the current config (startup sync). */
  syncDerivedFiles() {
    const cfg = this.getConfig();
    const values = this.resolveValues(cfg.values);
    writeIfChanged(this.tokensPath, this.generateTokensCss(values));
    writeIfChanged(this.contentPath, this.generateContentJson(values));
  }

  /** Validate + write config and regenerate derived files. Returns a result object. */
  applyConfig(rawValues) {
    const values = this.resolveValues(rawValues);
    const { errors, normalized } = this.validateValues(values);
    if (errors.length > 0) {
      return { ok: false, message: errors.join('; '), diff: '' };
    }

    const oldValues = this.getConfig().values || {};
    const changes = [];
    for (const param of this.getParams()) {
      const before = oldValues[param.id];
      const after = normalized[param.id];
      if (JSON.stringify(before) !== JSON.stringify(after)) {
        changes.push(`~ ${param.id}: ${JSON.stringify(before)} -> ${JSON.stringify(after)}`);
      }
    }

    const newConfig = { version: 1, values: normalized };
    const tokensCss = this.generateTokensCss(normalized);
    const contentJson = this.generateContentJson(normalized);

    const wroteConfig = writeIfChanged(this.configPath, `${JSON.stringify(newConfig, null, 2)}\n`);
    const wroteTokens = writeIfChanged(this.tokensPath, tokensCss);
    const wroteContent = writeIfChanged(this.contentPath, contentJson);

    this.config = newConfig;

    const touched = [];
    if (wroteConfig || changes.length > 0) touched.push('eeeditor.config.json');
    if (wroteTokens) touched.push('tokens.css');
    if (wroteContent) touched.push('content/home.json');

    return {
      ok: true,
      message: changes.length > 0
        ? `Applied ${changes.length} change(s): ${touched.join(', ')}`
        : 'Config unchanged; derived files are up to date.',
      diff: changes.join('\n'),
      config: newConfig
    };
  }
}

module.exports = { ProjectStore };
