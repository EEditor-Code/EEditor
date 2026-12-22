# EEditor Web security notes

- The daemon binds to `127.0.0.1` only and rejects non-localhost `Origin` headers on `/api/apply`.
- A random session token (32 hex chars) is generated per daemon start and checked on every
  WebSocket `/ws` connection (`?role=editor|preview&token=...`).
- Static file serving is whitelisted to the project directory and the bundled editor directory;
  path traversal is rejected.
- The preview page is treated as untrusted content: the preview bridge can only receive
  preview/style/pick messages and report `picked`/`ready`/`error`; it cannot trigger `apply`
  or write files.
- `POST /api/apply` only validates and writes schema-defined config values into the project's
  `eeeditor.config.json`, `tokens.css`, and `content/home.json`; no shell commands are executed.
- The preview bridge is dev-only: `init` never adds a permanent bridge `<script>` tag — the
  daemon injects it at `/preview/` serve time. `strip --check` fails if any bridge/runtime
  reference remains in the publish target.
- Never expose the daemon port publicly or put the session token in `localStorage`.
