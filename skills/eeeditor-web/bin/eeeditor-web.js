#!/usr/bin/env node
'use strict';

/**
 * eeeditor-web CLI (zero-dependency).
 *
 *   eeeditor-web doctor [--project <dir>]
 *   eeeditor-web init   [--project <dir>]
 *   eeeditor-web scan   [--project <dir>]
 *   eeeditor-web serve  [--project <dir>] [--editor <dir>] [--port <n>] [--open]
 *   eeeditor-web strip  [--project <dir> | --dist <dir>] [--dry-run] [--check]
 */

const fs = require('fs');
const path = require('path');
const { spawn } = require('child_process');

const { initProject } = require('../lib/init');
const { startServer } = require('../lib/serve');
const { stripTarget, checkTarget } = require('../lib/strip');

const SKILL_ROOT = path.resolve(__dirname, '..');
const DEFAULT_EDITOR = path.join(SKILL_ROOT, 'assets', 'editor');
const DEFAULT_BRIDGE = path.join(SKILL_ROOT, 'templates', 'preview-bridge.js');
const VERSION = '0.1.0';

function parseArgs(argv) {
  const args = { _: [] };
  for (let i = 0; i < argv.length; ++i) {
    const token = argv[i];
    if (token === '--dry-run' || token === '--check' || token === '--open' || token === '--source' || token === '--help' || token === '-h') {
      args[token.replace(/^-+/, '')] = true;
    } else if (token === '--project' || token === '--editor' || token === '--port' || token === '--dist' || token === '--token' || token === '--bridge') {
      if (i + 1 >= argv.length) {
        throw new Error(`missing value for ${token}`);
      }
      args[token.replace(/^-+/, '')] = argv[++i];
    } else if (token.startsWith('-')) {
      throw new Error(`unknown option: ${token}`);
    } else {
      args._.push(token);
    }
  }
  return args;
}

function printHelp() {
  console.log(`eeeditor-web v${VERSION} — EEditor Web live editing skill CLI

Commands:
  doctor [--project <dir>]      Check Node, bundled editor assets and project readiness
  init   [--project <dir>]      Scan a static HTML/CSS page; generate schema/config/tokens/content + markers
  scan   [--project <dir>]      Re-scan and merge into existing schema/config (keeps current values)
  serve  [--project <dir>] [--editor <dir>] [--port <n>] [--open]
                                Start local daemon, EEditor Web (WASM) and live preview
  strip  [--project <dir> | --dist <dir>] [--dry-run]
                                Remove editing runtime/markers before publishing
  strip  --check [--project <dir> | --dist <dir>]
                                Fail if any EEditor editing trace remains (CI gate)

Examples:
  eeeditor-web init --project ./my-site
  eeeditor-web serve --project ./my-site --open
  eeeditor-web strip --check --dist ./dist
  eeeditor-web strip --dist ./dist
`);
}

function parsePort(value, fallback) {
  if (value === undefined) {
    return fallback;
  }
  const num = Number(value);
  if (!Number.isInteger(num) || num < 0 || num > 65535) {
    throw new Error(`invalid port: ${value}`);
  }
  return num;
}

function openBrowser(url) {
  try {
    let cmd;
    let cmdArgs;
    if (process.platform === 'win32') {
      cmd = 'cmd';
      cmdArgs = ['/c', 'start', '', url];
    } else if (process.platform === 'darwin') {
      cmd = 'open';
      cmdArgs = [url];
    } else {
      cmd = 'xdg-open';
      cmdArgs = [url];
    }
    spawn(cmd, cmdArgs, { detached: true, stdio: 'ignore' }).unref();
  } catch (_) {
    /* ignore open failure */
  }
}

function commandDoctor(args) {
  const problems = [];
  const nodeMajor = Number((process.versions.node || '0').split('.')[0]);
  if (nodeMajor < 18) {
    problems.push(`Node.js 18+ required (current ${process.versions.node})`);
  }
  const editorFiles = ['index.html', 'index.js', 'index.wasm', 'web_bridge.js'];
  for (const name of editorFiles) {
    const file = path.join(args.editor ? path.resolve(args.editor) : DEFAULT_EDITOR, name);
    if (!fs.existsSync(file)) {
      problems.push(`missing editor asset: ${file}`);
    }
  }
  if (!fs.existsSync(DEFAULT_BRIDGE)) {
    problems.push(`missing preview bridge template: ${DEFAULT_BRIDGE}`);
  }
  const projectDir = path.resolve(args.project || '.');
  const hasSchema = fs.existsSync(path.join(projectDir, 'eeeditor.schema.json'));
  console.log(`Node: ${process.versions.node}`);
  console.log(`Skill: ${SKILL_ROOT}`);
  console.log(`Editor assets: ${args.editor ? path.resolve(args.editor) : DEFAULT_EDITOR}`);
  console.log(`Project: ${projectDir}`);
  console.log(`Project schema: ${hasSchema ? 'found' : 'not found (run "eeeditor-web init --project <dir>")'}`);
  if (problems.length > 0) {
    for (const p of problems) {
      console.error(`ERROR: ${p}`);
    }
    process.exitCode = 1;
    return;
  }
  console.log('OK: environment is ready');
}

function commandInit(args, label) {
  const projectDir = path.resolve(args.project || '.');
  const summary = initProject(projectDir, {});
  console.log(`${label}: ${summary.projectName} (${summary.entry})`);
  console.log(`  parameters : ${summary.paramCount}`);
  console.log(`  new tokens : ${summary.addedTokens.length}${summary.addedTokens.length ? ' (' + summary.addedTokens.join(', ') + ')' : ''}`);
  console.log(`  new content: ${summary.addedContent.length}${summary.addedContent.length ? ' (' + summary.addedContent.join(', ') + ')' : ''}`);
  console.log(`  files changed (${summary.changedFiles.length}):`);
  for (const file of summary.changedFiles) {
    console.log(`    ${path.relative(process.cwd(), file) || file}`);
  }
  console.log(`Next: eeeditor-web serve --project "${projectDir}" --open`);
}

async function commandServe(args) {
  const projectDir = path.resolve(args.project || '.');
  const editorDir = path.resolve(args.editor || DEFAULT_EDITOR);
  const port = parsePort(args.port, 4173);
  const result = await startServer({
    projectDir,
    editorDir,
    port,
    token: args.token,
    bridgePath: args.bridge || DEFAULT_BRIDGE,
    log: (line) => console.log(line)
  });
  console.log(`[daemon] EEditor Web daemon listening on ${result.url}`);
  console.log(`[daemon]   split view : ${result.url}`);
  console.log(`[daemon]   editor     : ${result.url}editor/`);
  console.log(`[daemon]   preview    : ${result.url}preview/`);
  console.log(`[daemon]   project    : ${projectDir}`);
  console.log(`[daemon]   editor dir : ${editorDir}`);
  console.log(`[daemon]   token      : ${result.token}`);
  if (args.open) {
    openBrowser(result.url);
  }
  const shutdown = () => {
    console.log('\n[daemon] shutting down');
    result.server.close(() => process.exit(0));
    setTimeout(() => process.exit(0), 500).unref();
  };
  process.on('SIGINT', shutdown);
  process.on('SIGTERM', shutdown);
}

function commandStrip(args) {
  const targetDir = path.resolve(args.dist ? args.dist : (args.project || '.'));
  if (args.check) {
    const result = checkTarget(targetDir);
    if (result.ok) {
      console.log(`strip --check: CLEAN (${result.targetDir})`);
      return;
    }
    console.error(`strip --check: found ${result.matches.length} EEditor editing trace(s) in ${result.targetDir}:`);
    for (const m of result.matches) {
      console.error(`  ${path.relative(process.cwd(), m.file) || m.file}${m.line ? ':' + m.line : ''}  [${m.reason}]${m.text ? '  ' + m.text : ''}`);
    }
    process.exitCode = 1;
    return;
  }
  const result = stripTarget(targetDir, { dryRun: !!args['dry-run'] });
  const mode = result.dryRun ? 'dry-run' : 'stripped';
  console.log(`strip (${mode}): ${result.targetDir}`);
  console.log(`  files modified: ${result.changed.length}`);
  for (const file of result.changed) {
    console.log(`    ${path.relative(process.cwd(), file) || file}`);
  }
  console.log(`  files deleted : ${result.deleted.length}`);
  for (const file of result.deleted) {
    console.log(`    ${path.relative(process.cwd(), file) || file}`);
  }
  if (result.dryRun) {
    console.log('  (no files were changed)');
  } else {
    console.log(`  next: eeeditor-web strip --check ${args.dist ? '--dist "' + targetDir + '"' : '--project "' + targetDir + '"'}`);
  }
}

async function main() {
  const args = parseArgs(process.argv.slice(2));
  const command = args._[0];
  if (!command || args.help || command === 'help' || command === '--help') {
    printHelp();
    return;
  }
  switch (command) {
    case 'version':
    case '--version':
      console.log(VERSION);
      return;
    case 'doctor':
      commandDoctor(args);
      return;
    case 'init':
      commandInit(args, 'init');
      return;
    case 'scan':
      commandInit(args, 'scan');
      return;
    case 'serve':
      await commandServe(args);
      return;
    case 'strip':
      commandStrip(args);
      return;
    default:
      throw new Error(`unknown command: ${command}`);
  }
}

main().catch((err) => {
  console.error(`eeeditor-web: ${err && err.message ? err.message : err}`);
  process.exit(1);
});
