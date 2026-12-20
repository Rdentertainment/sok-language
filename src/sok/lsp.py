"""Minimal stdio Language Server Protocol implementation for SOK."""
from __future__ import annotations
import json
import re
import sys
from typing import TextIO
from .lexer import KEYWORDS, LexerError
from .parser import ParseError, parse

KEYWORD_HELP = {
    "tulis": "Nampilkeun nilai ka output.",
    "tetep": "Nyieun variabel anu teu bisa di-assign deui.",
    "robah": "Nyieun variabel anu bisa dirobah.",
    "mun": "Ngamimitian kondisi if.",
    "lain": "Cabang alternatif lamun kondisi salah.",
    "salila": "Ngulang blok salila kondisi leres.",
    "keur": "Ngulang unggal unsur dina kumpulan.",
    "dina": "Ngenalkeun kumpulan dina loop keur.",
    "fungsi": "Ngadéklarasikeun fungsi.",
    "balikeun": "Mulangkeun nilai tina fungsi.",
    "leres": "Nilai boolean true.",
    "salah": "Nilai boolean false.",
    "kosong": "Nilai null.",
    "jeung": "Operator logika AND; evaluasi pondok.",
    "atawa": "Operator logika OR; evaluasi pondok.",
    "teu": "Operator logika NOT.",
    "paké": "Ngimpor modul lokal .sok.",
}
BUILTINS = (
    "panjang", "konci", "nilai", "jinis", "asupkeun", "cabut",
    "gedekeun", "leutikkeun", "potong", "mutlak", "buleudkeun",
    "handap", "luhur", "pangluhurna", "panghandapna", "rapihkeun",
    "ganti", "aya", "kana_teks", "kana_angka",
)

def analyze_document(source: str) -> list[dict]:
    """Return LSP diagnostics for the first lexical or syntax error."""
    try:
        parse(source)
    except LexerError as exc:
        line, col = max(0, exc.line - 1), max(0, exc.column - 1)
        return [{"range": {"start": {"line": line, "character": col},
                           "end": {"line": line, "character": col + 1}},
                 "severity": 1, "source": "sok", "code": "lexical-error",
                 "message": exc.message}]
    except ParseError as exc:
        line, col = max(0, (exc.line or 1) - 1), max(0, (exc.column or 1) - 1)
        return [{"range": {"start": {"line": line, "character": col},
                           "end": {"line": line, "character": col + 1}},
                 "severity": 1, "source": "sok", "code": "syntax-error",
                 "message": exc.message}]
    return []

def completion_items(prefix: str = "") -> list[dict]:
    """Build deterministic keyword and built-in completion items."""
    names = sorted(set(KEYWORDS) | set(BUILTINS))
    return [{"label": name, "kind": 3 if name in BUILTINS else 14,
             "detail": "SOK built-in" if name in BUILTINS else "SOK keyword"}
            for name in names if name.startswith(prefix)]

def hover_for_word(word: str) -> dict | None:
    if word in KEYWORD_HELP:
        return {"contents": {"kind": "markdown", "value": f"**{word}** — {KEYWORD_HELP[word]}"}}
    if word in BUILTINS:
        return {"contents": {"kind": "markdown", "value": f"**{word}()** — fungsi bawaan SOK."}}
    return None

class SOKLanguageServer:
    """Small LSP server supporting diagnostics, completion, and hover."""
    def __init__(self):
        self.documents: dict[str, str] = {}
        self.shutdown_requested = False

    def _publish(self, uri: str) -> dict:
        return {"jsonrpc": "2.0", "method": "textDocument/publishDiagnostics",
                "params": {"uri": uri, "diagnostics": analyze_document(self.documents[uri])}}

    def handle(self, message: dict) -> list[dict]:
        method, params = message.get("method"), message.get("params") or {}
        request_id = message.get("id")
        responses = []
        if method == "initialize":
            responses.append({"jsonrpc": "2.0", "id": request_id, "result": {
                "capabilities": {"textDocumentSync": 1,
                                 "completionProvider": {"triggerCharacters": [" "]},
                                 "hoverProvider": True},
                "serverInfo": {"name": "sok-language-server", "version": "0.1.0"}}})
        elif method == "shutdown":
            self.shutdown_requested = True
            responses.append({"jsonrpc": "2.0", "id": request_id, "result": None})
        elif method == "textDocument/didOpen":
            doc = params.get("textDocument", {})
            uri, source = doc.get("uri"), doc.get("text", "")
            if uri:
                self.documents[uri] = source
                responses.append(self._publish(uri))
        elif method == "textDocument/didChange":
            doc = params.get("textDocument", {})
            uri, changes = doc.get("uri"), params.get("contentChanges", [])
            if uri and changes:
                self.documents[uri] = changes[-1].get("text", self.documents.get(uri, ""))
                responses.append(self._publish(uri))
        elif method == "textDocument/didClose":
            uri = params.get("textDocument", {}).get("uri")
            if uri:
                self.documents.pop(uri, None)
                responses.append({"jsonrpc": "2.0", "method": "textDocument/publishDiagnostics",
                                  "params": {"uri": uri, "diagnostics": []}})
        elif method == "textDocument/completion":
            pos = params.get("position", {})
            uri = params.get("textDocument", {}).get("uri")
            lines = self.documents.get(uri, "").splitlines()
            line_no = pos.get("line", 0)
            line = lines[line_no] if 0 <= line_no < len(lines) else ""
            before = line[:pos.get("character", len(line))]
            match = re.search(r"[\wÀ-ÿ_]+$", before, re.UNICODE)
            prefix = match.group(0) if match else ""
            responses.append({"jsonrpc": "2.0", "id": request_id,
                              "result": {"isIncomplete": False, "items": completion_items(prefix)}})
        elif method == "textDocument/hover":
            uri = params.get("textDocument", {}).get("uri")
            pos = params.get("position", {})
            lines = self.documents.get(uri, "").splitlines()
            line_no = pos.get("line", 0)
            line = lines[line_no] if 0 <= line_no < len(lines) else ""
            col = max(0, min(pos.get("character", 0), len(line)))
            before = re.search(r"[\wÀ-ÿ_]+$", line[:col], re.UNICODE)
            after = re.search(r"^[\wÀ-ÿ_]+", line[col:], re.UNICODE)
            word = (before.group(0) if before else "") or (after.group(0) if after else "")
            responses.append({"jsonrpc": "2.0", "id": request_id, "result": hover_for_word(word)})
        elif request_id is not None:
            responses.append({"jsonrpc": "2.0", "id": request_id,
                              "error": {"code": -32601, "message": f"Method not found: {method}"}})
        return responses

def _read_message(stream: TextIO) -> dict | None:
    headers = {}
    while True:
        line = stream.readline()
        if not line:
            return None
        if line in ("\r\n", "\n"):
            break
        if ":" in line:
            key, value = line.split(":", 1)
            headers[key.lower().strip()] = value.strip()
    length = int(headers.get("content-length", "0"))
    if length <= 0:
        raise ValueError("Missing or invalid Content-Length header")
    body = stream.read(length)
    if len(body) != length:
        return None
    return json.loads(body)

def _write_message(stream: TextIO, message: dict) -> None:
    body = json.dumps(message, ensure_ascii=False, separators=(",", ":"))
    stream.write(f"Content-Length: {len(body.encode('utf-8'))}\r\n\r\n{body}")
    stream.flush()

def serve(input_stream: TextIO = sys.stdin, output_stream: TextIO = sys.stdout) -> int:
    server = SOKLanguageServer()
    while True:
        message = _read_message(input_stream)
        if message is None:
            break
        for response in server.handle(message):
            _write_message(output_stream, response)
        if message.get("method") == "exit":
            break
    return 0
