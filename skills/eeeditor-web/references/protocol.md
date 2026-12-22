# EEditor Web protocol & data contract

## Project files

| File | Role |
|---|---|
| `eeeditor.schema.json` | editable parameter definitions (id / label / group / type / binding / default / options / unit) |
| `eeeditor.config.json` | current values (`{ "version": 1, "values": { "<id>": <value> } }`) |
| `tokens.css` | generated CSS variables from token bindings (production output) |
| `content/home.json` | flat content map (`contentKey` → text) from content bindings (production output) |
| `content-loader.js` | optional production helper loading `content/home.json` into `[data-ee-key]` |
| `data-ee-id` on elements | editor anchor (removed by `strip`) |
| `data-ee-key` on elements | content binding key (kept after `strip`; product content mechanism) |

Parameter types and editor widgets:

| schema `type` | property widget | config value |
|---|---|---|
| `color` | `EColor` swatch + picker | `"#RRGGBB"` |
| `length` | double + unit | number (+ schema `unit`, e.g. `"px"`) |
| `number` | double | number |
| `text` | text input | string |
| `enum` | combo (`ifEnum`) | option value string |
| `bool` | checkbox | boolean (`trueValue`/`falseValue` for CSS var emission) |

Bindings:

- `{ "kind": "token", "cssVar": "--color-primary" }` → applied as CSS var + written to `tokens.css`
- `{ "kind": "content", "contentKey": "hero.title", "dataEeId": "hero-title" }` →
  preview updates `[data-ee-id="hero-title"]` text, Apply writes `content/home.json`

## Daemon HTTP API

- `GET /api/session` → `{ token, wsPath: "/ws", project, editorUrl, previewUrl }`
- `GET /api/schema` → schema JSON
- `GET /api/config` → config JSON
- `POST /api/apply` body `{ "config": { "version": 1, "values": { ... } } }`
  (or `{ "values": {...} }`) → validates + writes config, `tokens.css`, `content/home.json`;
  returns `{ ok, message, diff }`
- `GET /__eeeditor__/bridge.js` → dev-only preview bridge (injected into `/preview/*.html`)

## WebSocket `/ws?role=editor|preview&token=...`

- editor → preview: `previewUpdate { cssVars, content }`, `pickMode { enabled }`,
  `select { dataEeId }`, `viewport { ... }`
- preview → editor: `ready { url, framework }`, `picked { dataEeId, selector, tag, text, rect, computedStyle }`,
  `error { message }`
- editor → daemon: `apply { config }` → reply `applyResult { ok, message, diff }`
- daemon → both: `state { editors, previews }`

All messages are JSON objects with a `type` field. The daemon validates the session token and
only accepts localhost origins.

## Strip checklist (`strip --check`)

Fails if any of these remain in the target directory:
`data-ee-id`, `eeeditor-preview-bridge`, `__eeeditor__`, `eeeditor.schema.json`,
`eeeditor.config.json`, `eeeditor-web`, or files named `eeeditor.schema.json` /
`eeeditor.config.json` / `eeeditor-preview-bridge.js`.
