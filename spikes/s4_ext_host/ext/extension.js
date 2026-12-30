'use strict';

// Throwaway S4 probe extension: a real CommonJS VS Code extension that registers one command
// through the `vscode` API. It runs in the Node sidecar against the minimal shim in sidecar.mjs.
const vscode = require('vscode');

function activate(context) {
  const disposable = vscode.commands.registerCommand('bloodIdeProbe.greet', (name) => {
    const who = name || 'world';
    vscode.window.showInformationMessage(`Hello, ${who}, from a VS Code extension`);
    return {
      greeting: `Hello, ${who}!`,
      extensionPath: context.extensionPath,
      node: process.version,
    };
  });
  context.subscriptions.push(disposable);
  return { activated: true };
}

function deactivate() {
  return { deactivated: true };
}

module.exports = { activate, deactivate };
