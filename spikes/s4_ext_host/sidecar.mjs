// Throwaway S4 probe: a Node-compatible extension-host sidecar for exactly one extension.
// It is NOT production bridge code. It loads a real VS Code extension (package.json + main),
// provides a minimal `vscode` module shim, activates the extension, and speaks newline-delimited
// JSON RPC over stdio with the Blood mock command registry in main.blood.
import path from 'node:path';
import fs from 'node:fs';
import Module, { createRequire } from 'node:module';
import readline from 'node:readline';

const extDir = path.resolve(process.argv[2]);
if (!extDir || !fs.existsSync(path.join(extDir, 'package.json'))) {
  process.stderr.write(`sidecar: usage: node sidecar.mjs <extension-dir>\n`);
  process.exit(2);
}

const registered = new Map();
const uiCalls = [];
const logs = [];

function makeUri(p) {
  return {
    scheme: 'file',
    fsPath: p,
    path: p.replace(/\\/g, '/'),
    toString() { return 'file:///' + this.path; },
  };
}

const vscodeShim = {
  version: '1.136.2-shim',
  commands: {
    registerCommand(id, callback) {
      registered.set(id, callback);
      return { dispose() { registered.delete(id); } };
    },
    async executeCommand(id, ...args) {
      const callback = registered.get(id);
      if (!callback) throw new Error(`command not registered: ${id}`);
      return callback(...args);
    },
  },
  window: {
    showInformationMessage(message, ...items) {
      uiCalls.push({ api: 'showInformationMessage', message, items });
      return Promise.resolve(undefined);
    },
    createOutputChannel(name) {
      return {
        name,
        append(v) { logs.push({ channel: name, value: String(v) }); },
        appendLine(v) { logs.push({ channel: name, value: String(v) }); },
        dispose() {},
      };
    },
  },
  workspace: {
    workspaceFolders: [{ uri: makeUri(path.dirname(extDir)), name: 's4-probe', index: 0 }],
  },
  Uri: { file: makeUri },
  EventEmitter: class {
    constructor() { this.listeners = []; }
    get event() {
      return (listener) => {
        this.listeners.push(listener);
        return { dispose: () => { this.listeners = this.listeners.filter((l) => l !== listener); } };
      };
    }
    fire(value) { for (const listener of this.listeners) listener(value); }
    dispose() { this.listeners = []; }
  },
  Disposable: class {
    constructor(callOnDispose) { this.callOnDispose = callOnDispose; }
    dispose() { if (this.callOnDispose) this.callOnDispose(); }
  },
  ExtensionMode: { Production: 1, Development: 2, Test: 3 },
};

// Intercept CommonJS `require('vscode')` before loading the extension.
const originalLoad = Module._load;
Module._load = function patchedLoad(request, parent, isMain) {
  if (request === 'vscode') return vscodeShim;
  return originalLoad.apply(this, arguments);
};

function emit(obj) {
  process.stdout.write(JSON.stringify(obj) + '\n');
}

const manifest = JSON.parse(fs.readFileSync(path.join(extDir, 'package.json'), 'utf8'));
const req = createRequire(path.join(extDir, 'package.json'));
const entryPath = path.resolve(extDir, manifest.main || './extension.js');
const extension = req(entryPath);
const context = {
  subscriptions: [],
  extensionPath: extDir,
  extensionUri: makeUri(extDir),
  extensionMode: vscodeShim.ExtensionMode.Development,
};

let activateResult;
try {
  activateResult = extension.activate ? await extension.activate(context) : undefined;
  emit({
    type: 'ready',
    sidecarPid: process.pid,
    node: process.version,
    extension: `${manifest.publisher}.${manifest.name}@${manifest.version}`,
    contributesCommands: (manifest.contributes?.commands || []).map((c) => c.command),
    registeredCommands: [...registered.keys()],
    activateResult: activateResult ?? null,
  });
} catch (err) {
  emit({ type: 'error', phase: 'activate', message: String(err && err.stack || err) });
  process.exit(1);
}

const rl = readline.createInterface({ input: process.stdin, crlfDelay: Infinity });
for await (const line of rl) {
  if (!line.trim()) continue;
  let msg;
  try { msg = JSON.parse(line); } catch (err) {
    emit({ type: 'error', phase: 'parse', message: String(err) });
    continue;
  }
  if (msg.type === 'invoke') {
    try {
      const result = await vscodeShim.commands.executeCommand(msg.command, ...(msg.args || []));
      emit({ type: 'result', id: msg.id, command: msg.command, result: result ?? null, uiCalls, logs });
    } catch (err) {
      emit({ type: 'result', id: msg.id, command: msg.command, error: String(err && err.message || err) });
    }
  } else if (msg.type === 'deactivate') {
    let deactivated = null;
    try { deactivated = extension.deactivate ? await extension.deactivate() : null; } catch (err) { deactivated = { error: String(err) }; }
    for (const d of context.subscriptions) { try { d.dispose(); } catch {} }
    emit({ type: 'bye', deactivated, uiCalls, logs, remainingCommands: [...registered.keys()] });
    break;
  } else {
    emit({ type: 'error', phase: 'rpc', message: `unknown type ${msg.type}` });
  }
}
process.exit(0);
