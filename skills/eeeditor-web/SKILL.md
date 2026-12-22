---
name: eeeditor-web
description: Add live visual editing (EEditor Web, a WASM/ImGui property editor) to an AI-generated static web page — scan tokens/content into eeeditor.schema.json/config, serve the editor with live preview and element picking, apply changes back to source, and strip all editing features before publishing. Use when the user asks to add visual editing / 微调 to a web page, or to remove editing capability before release.
---

# EEditor Web — AI-generated web page live editing

This skill turns a static single-page frontend (HTML + CSS + JS) into a page that a
non-developer can visually edit with **EEditor Web** (Dear ImGui + WebAssembly), then
removes every editing trace before publishing.

All commands below are invoked through the bundled CLI (no global install needed).
Resolve `SKILL_DIR` as the directory that contains this `SKILL.md`:

```bash
SKILL_DIR="<directory containing this SKILL.md>"
CLI="node \"$SKILL_DIR/bin/eeeditor-web.js\""
# e.g. node skills/eeeditor-web/bin/eeeditor-web.js doctor
```

Current scope: **static HTML/CSS single-page projects** (no Vite/Next dev server yet).
The bundled editor (`assets/editor/`) is a prebuilt EEditor Web WASM app — do not rebuild it.

## Workflow

### 1. Preflight

```bash
node "$SKILL_DIR/bin/eeeditor-web.js" doctor --project <project-dir>
```

Checks Node.js ≥ 18, bundled editor assets and whether the project already has a schema.

### 2. Add editing capability (`init` / `scan`)

```bash
node "$SKILL_DIR/bin/eeeditor-web.js" init --project <project-dir>
# after the AI regenerates the page, re-scan (keeps existing config values):
node "$SKILL_DIR/bin/eeeditor-web.js" scan --project <project-dir>
```

What `init` does (static HTML/CSS only):
- extracts editable CSS variables from `:root` → `eeeditor.schema.json` + `eeeditor.config.json`
- ensures `tokens.css` (generated from config) is linked from the HTML (overrides `:root` vars)
- selects editable text (headings `h1-h3`, buttons, `a.btn`, badges, subtitle/desc paragraphs),
  injects `data-ee-id="..."` and `data-ee-key="..."` markers
- writes `content/home.json` and, if the page has no content loader yet, `content-loader.js`
  (loads content keys into the page; this is production content functionality, not editor code)

Review `git diff` / the listed changed files. Do not edit business logic, layout structure or
routing. Existing `eeeditor.config.json` values are preserved by `init`/`scan`.

### 3. Open the editor (`serve`)

```bash
node "$SKILL_DIR/bin/eeeditor-web.js" serve --project <project-dir> --port 4173 --open
```

The local daemon binds to `127.0.0.1` with a random session token and serves:
- `http://127.0.0.1:<port>/` — split view: EEditor Web (left) + live preview (right)
- `/editor/` — EEditor Web (WASM/ImGui)
- `/preview/` — the page with the dev-only preview bridge injected on the fly
- `/api/schema`, `/api/config`, `/api/apply`, `/ws` — used by the editor/preview

Tell the user how to edit:
1. **Hierarchy** (left tree): pick a token (Colors / Typography / Shape / Spacing…) or a
   content item.
2. **Inspector** (right): edit the value. Tokens (color, length, enum, bool) update the
   preview instantly via CSS variables; text content updates live too.
3. **Toolbar / Web menu** (top): `Pick` → click an element in the preview to jump to its
   parameter; `Apply` writes `eeeditor.config.json`, `tokens.css` and `content/home.json`;
   `Reload` re-reads schema/config. The toolbar also shows `Synced/Modified` + preview count.
4. Stop the daemon with Ctrl+C when done (the daemon never writes outside the project dir).

### 4. Remove editing before publishing (`strip`)

Run the check first (exit code 1 if any editing trace remains — use as a CI gate), then strip:

```bash
# release output directory (recommended if you build to dist/):
node "$SKILL_DIR/bin/eeeditor-web.js" strip --check --dist <dist-dir>
node "$SKILL_DIR/bin/eeeditor-web.js" strip --dist <dist-dir>

# or clean the source site directory directly (backup with git first):
node "$SKILL_DIR/bin/eeeditor-web.js" strip --project <project-dir> --dry-run
node "$SKILL_DIR/bin/eeeditor-web.js" strip --project <project-dir>
node "$SKILL_DIR/bin/eeeditor-web.js" strip --check --project <project-dir>
```

`strip` removes:
- preview bridge `<script>` tags and related HTML comments
- `data-ee-id` editor anchor attributes
- `eeeditor.schema.json`, `eeeditor.config.json`, `eeeditor-preview-bridge.js`
- "Generated from eeeditor.config.json" comment in `tokens.css`

`strip` keeps production content: `tokens.css`, `content/home.json`, `content-loader.js`
and `data-ee-key` content bindings. The page must still load and show the applied tokens/content
after stripping — verify by opening the stripped page (or serving it with any static server) and
running `strip --check` again (it must print `CLEAN`).

> If the user wants to keep editing later, keep the schema/config in source control (or run
> `init`/`scan` again); `strip --source` is destructive and requires a git-clean state or backup.

## Guardrails

- Only bind the daemon to `127.0.0.1`; never expose the token or proxy the daemon publicly.
- Do not modify application logic, state, layout structure or dependencies — only token/content
  parameters and their bindings generated by `init`/`scan`.
- Always show what `init`/`scan`/`strip` changed; prefer `--dry-run` + `git diff` before writing.
- Before publishing always run `strip --check` and make sure it reports `CLEAN`.
- Current version handles static HTML/CSS projects; if the project is Vite/Next/React with
  build-time rendering, stop and tell the user it is not supported yet.

## Reference

- Protocol & schema: `references/protocol.md`
- Security notes: `references/security.md`
- Preview bridge template: `templates/preview-bridge.js`
- Bundled editor assets: `assets/editor/` (index.html / index.js / index.wasm / web_bridge.js)
