const vscode = require("vscode");
const path = require("path");
const { LanguageClient } = require("vscode-languageclient/node");

let client;

function activate(context) {
  const config = vscode.workspace.getConfiguration("sok.languageServer");
  const command = config.get("command", "sok-lsp");
  const args = config.get("args", []);
  const serverOptions = {
    command,
    args,
    options: {
      cwd: vscode.workspace.workspaceFolders?.[0]?.uri.fsPath,
      env: process.env
    }
  };
  const clientOptions = {
    documentSelector: [{ scheme: "file", language: "sok" }],
    synchronize: {
      fileEvents: vscode.workspace.createFileSystemWatcher("**/*.sok")
    }
  };
  client = new LanguageClient(
    "sokLanguageServer",
    "SOK Language Server",
    serverOptions,
    clientOptions
  );
  context.subscriptions.push(client);
  return client.start();
}

async function deactivate() {
  if (client) await client.stop();
}

module.exports = { activate, deactivate };
