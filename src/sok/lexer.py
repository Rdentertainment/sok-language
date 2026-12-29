"""Tokenizer for the SOK 0.1 language."""
from dataclasses import dataclass

KEYWORDS = {
    "tulis": "TULIS", "tetep": "TETEP", "robah": "ROBAH",
    "mun": "MUN", "lain": "LAIN", "salila": "SALILA", "keur": "KEUR", "dina": "DINA", "fungsi": "FUNGSI",
    "paké": "IMPORT",
    "balikeun": "BALIKEUN", "leres": "TRUE",
    "salah": "FALSE", "kosong": "NULL",
    "jeung": "JEUNG", "atawa": "ATAWA", "teu": "TEU",
}

@dataclass(frozen=True)
class Token:
    kind: str
    value: object
    line: int
    column: int


def _parse_integer_literal(raw: str) -> int:
    """Parse an integer literal without Python's configurable digit limit."""
    value = 0
    for offset in range(0, len(raw), 9):
        chunk = raw[offset:offset + 9]
        value = value * (10 ** len(chunk)) + int(chunk, 10)
    return value


class LexerError(Exception):
    def __init__(self, message, line, column):
        self.message = message
        self.line = line
        self.column = column
        super().__init__(f"SOK lexical error at line {line}, column {column}: {message}")

class Lexer:
    @staticmethod
    def _identifier_start(ch: str) -> bool:
        return ch == "_" or ch == "é" or ch in "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"

    @staticmethod
    def _identifier_continue(ch: str) -> bool:
        return Lexer._identifier_start(ch) or ch in "0123456789"

    def __init__(self, source: str):
        self.source = source
        self.i = 0
        self.line = 1
        self.column = 1

    def _advance(self):
        ch = self.source[self.i]
        self.i += 1
        if ch == "\n":
            self.line += 1
            self.column = 1
        else:
            self.column += 1
        return ch

    def _peek(self, offset=0):
        pos = self.i + offset
        return self.source[pos] if pos < len(self.source) else "\0"

    def scan(self):
        out = []
        while self.i < len(self.source):
            ch = self._peek()
            if ch in " \r\t":
                self._advance()
                continue
            if ch == "\n":
                line, col = self.line, self.column
                self._advance()
                out.append(Token("NEWLINE", "\n", line, col))
                continue
            if ch == "#":
                while self.i < len(self.source) and self._peek() != "\n":
                    self._advance()
                continue
            line, col = self.line, self.column
            if ch in "0123456789":
                start = self.i
                while self._peek() in "0123456789":
                    self._advance()
                if self._peek() == "." and self._peek(1) in "0123456789":
                    self._advance()
                    while self._peek() in "0123456789":
                        self._advance()
                raw = self.source[start:self.i]
                out.append(Token("NUMBER", float(raw) if "." in raw else _parse_integer_literal(raw), line, col))
                continue
            if self._identifier_start(ch):
                start = self.i
                while self._identifier_continue(self._peek()):
                    self._advance()
                word = self.source[start:self.i]
                out.append(Token(KEYWORDS.get(word, "IDENT"), word, line, col))
                continue
            if ch == "'" or ch == '"':
                quote = self._advance()
                chars = []
                while self.i < len(self.source) and self._peek() != quote:
                    current = self._advance()
                    if current == "\\":
                        if self.i >= len(self.source):
                            break
                        escaped = self._advance()
                        chars.append({"n": "\n", "t": "\t", "r": "\r"}.get(escaped, escaped))
                    else:
                        chars.append(current)
                if self._peek() != quote:
                    raise LexerError("string teu ditutup", line, col)
                self._advance()
                out.append(Token("STRING", "".join(chars), line, col))
                continue
            two = ch + self._peek(1)
            if two in ("==", "!=", "<=", ">="):
                self._advance()
                self._advance()
                out.append(Token(two, two, line, col))
                continue
            if ch in "+-*/%(){}[],=<>!:":
                self._advance()
                out.append(Token(ch, ch, line, col))
                continue
            raise LexerError(f"karakter teu dikenal {ch!r}", line, col)
        out.append(Token("EOF", None, self.line, self.column))
        return out
