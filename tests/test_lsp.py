import io
import json
import unittest

from sok.lsp import (
    SOKLanguageServer,
    analyze_document,
    completion_items,
    hover_for_word,
    serve,
)


class SOKLanguageServerTests(unittest.TestCase):
    def test_valid_source_has_no_diagnostics(self):
        self.assertEqual(analyze_document('tulis "Halo dunya!"\n'), [])

    def test_lexer_error_becomes_lsp_diagnostic(self):
        diagnostic = analyze_document("tulis @")[0]
        self.assertEqual(diagnostic["code"], "lexical-error")
        self.assertEqual(diagnostic["range"]["start"], {"line": 0, "character": 6})

    def test_parser_error_becomes_lsp_diagnostic(self):
        diagnostic = analyze_document("mun leres {\ntulis 1")[0]
        self.assertEqual(diagnostic["code"], "syntax-error")
        self.assertEqual(diagnostic["range"]["start"]["line"], 1)

    def test_completion_includes_keywords_and_builtins(self):
        labels = {item["label"] for item in completion_items()}
        self.assertIn("tulis", labels)
        self.assertIn("panjang", labels)
        self.assertEqual([item["label"] for item in completion_items("tu")], ["tulis"])

    def test_hover_explains_keyword_and_builtin(self):
        self.assertIn("kondisi", hover_for_word("mun")["contents"]["value"])
        self.assertIn("fungsi bawaan", hover_for_word("panjang")["contents"]["value"])
        self.assertIsNone(hover_for_word("ngaran"))

    def test_open_change_and_close_publish_diagnostics(self):
        server, uri = SOKLanguageServer(), "file:///conto.sok"
        opened = server.handle({
            "method": "textDocument/didOpen",
            "params": {"textDocument": {"uri": uri, "text": "tulis @"}},
        })
        self.assertEqual(opened[0]["params"]["diagnostics"][0]["code"], "lexical-error")
        changed = server.handle({
            "method": "textDocument/didChange",
            "params": {"textDocument": {"uri": uri}, "contentChanges": [{"text": "tulis 1"}]},
        })
        self.assertEqual(changed[0]["params"]["diagnostics"], [])
        closed = server.handle({
            "method": "textDocument/didClose",
            "params": {"textDocument": {"uri": uri}},
        })
        self.assertEqual(closed[0]["params"]["diagnostics"], [])
        self.assertNotIn(uri, server.documents)

    def test_initialize_and_completion_requests(self):
        server = SOKLanguageServer()
        init = server.handle({"jsonrpc": "2.0", "id": 1, "method": "initialize"})
        self.assertTrue(init[0]["result"]["capabilities"]["hoverProvider"])
        completion = server.handle({
            "jsonrpc": "2.0", "id": 2, "method": "textDocument/completion",
            "params": {"textDocument": {"uri": "file:///x.sok"},
                       "position": {"line": 0, "character": 0}},
        })
        self.assertTrue(completion[0]["result"]["items"])

    def test_stdio_protocol_handles_utf8_payload(self):
        messages = [
            {"jsonrpc": "2.0", "id": 1, "method": "initialize"},
            {"jsonrpc": "2.0", "method": "textDocument/didOpen",
             "params": {"textDocument": {"uri": "file:///sok.sok",
                                         "text": 'tulis "Basa Sunda: hébat"'}}},
            {"jsonrpc": "2.0", "method": "exit"},
        ]
        chunks = []
        for message in messages:
            body = json.dumps(message, ensure_ascii=False).encode("utf-8")
            chunks.append(f"Content-Length: {len(body)}\r\n\r\n".encode("ascii") + body)
        output = io.BytesIO()
        self.assertEqual(serve(io.BytesIO(b"".join(chunks)), output), 0)
        raw = output.getvalue()
        self.assertIn(b'"diagnostics":[]', raw)
        self.assertEqual(raw.count(b"Content-Length:"), 2)
        self.assertIn(b"Content-Length:", raw)


    def test_hover_resolves_word_when_cursor_is_inside_it(self):
        server = SOKLanguageServer()
        server.documents["file:///x.sok"] = "tulis 1 mun leres {}"
        response = server.handle({
            "jsonrpc": "2.0", "id": 3, "method": "textDocument/hover",
            "params": {"textDocument": {"uri": "file:///x.sok"},
                       "position": {"line": 0, "character": 9}},
        })
        self.assertIn("kondisi", response[0]["result"]["contents"]["value"])

if __name__ == "__main__":
    unittest.main()
