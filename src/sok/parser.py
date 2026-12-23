"""Recursive-descent parser for SOK."""
from dataclasses import dataclass
from .lexer import Lexer, Token

class ParseError(Exception):
    def __init__(self, message, token=None):
        self.message = message
        self.line = token.line if token is not None else None
        self.column = token.column if token is not None else None
        if token is not None:
            message = f"SOK syntax error at line {token.line}, column {token.column}: {message}"
        super().__init__(message)

@dataclass
class Node:
    kind: str
    values: tuple = ()
    line: int | None = None
    column: int | None = None
    source_line: str | None = None

class Parser:
    def __init__(self, tokens, source_lines=None):
        self.tokens = tokens
        self.source_lines = source_lines or []
        self.i = 0

    def make_node(self, kind, values=(), token=None):
        token = token or self.tokens[max(0, self.i - 1)]
        source_line = (
            self.source_lines[token.line - 1]
            if token.line is not None and token.line <= len(self.source_lines)
            else None
        )
        return Node(kind, values, token.line, token.column, source_line)

    def peek(self): return self.tokens[self.i]
    def check(self, *kinds): return self.peek().kind in kinds
    def take(self):
        token = self.peek(); self.i += 1; return token
    def match(self, *kinds):
        if self.check(*kinds): return self.take()
        return None
    def expect(self, kind, message=None):
        if self.check(kind): return self.take()
        t = self.peek()
        raise ParseError(message or f"Expected {kind}, got {t.kind}", t)
    def separators(self):
        found = False
        while self.match("NEWLINE"):
            found = True
        return found

    def parse(self):
        statements = []
        self.separators()
        while not self.check("EOF"):
            statements.append(self.statement())
            separated = self.separators()
            if not self.check("EOF") and not separated:
                raise ParseError("kudu aya garis anyar antara pernyataan", self.peek())
        return self.make_node("block", (statements,))

    def statement(self):
        if self.match("IMPORT"):
            token = self.tokens[self.i - 1]
            name = self.expect("IDENT", "Sanggeus 'paké' kudu aya ngaran modul")
            return self.make_node("import", (name.value,), token)
        if self.match("TULIS"): return self.make_node("print", (self.expression(),))
        if self.match("TETEP"): return self.declaration(False)
        if self.match("ROBAH"): return self.declaration(True)
        if self.match("MUN"):
            condition = self.expression()
            then = self.block()
            after_then = self.i
            self.separators()
            if self.match("LAIN"):
                other = self.block()
            else:
                self.i = after_then
                other = None
            return self.make_node("if", (condition, then, other))
        if self.match("SALILA"):
            condition = self.expression()
            return self.make_node("while", (condition, self.block()))
        if self.match("KEUR"):
            name = self.expect("IDENT", "Expected iteration variable").value
            self.expect("DINA", "Expected 'dina' after iteration variable")
            iterable = self.expression()
            return self.make_node("for", (name, iterable, self.block()))
        if self.match("FUNGSI"):
            name = self.expect("IDENT", "Expected function name").value
            self.expect("(")
            self.separators()
            params = []
            if not self.check(")"):
                params.append(self.expect("IDENT").value)
                self.separators()
                while self.match(","):
                    self.separators()
                    params.append(self.expect("IDENT").value)
                    self.separators()
            self.expect(")")
            return self.make_node("function", (name, params, self.block()))
        if self.match("BALIKEUN"):
            return self.make_node("return", (None if self.check("NEWLINE", "}", "EOF") else self.expression(),))
        if self.check("IDENT"):
            if self.tokens[self.i + 1].kind == "=":
                name = self.take().value
                self.take()
                return self.make_node("assign", (name, self.expression()))
            if self.tokens[self.i + 1].kind == "[":
                saved = self.i
                target = self.expression()
                if self.match("="):
                    if target.kind != "index":
                        raise ParseError("target assignment teu valid", self.tokens[saved])
                    return self.make_node("index_assign", (target.values[0], target.values[1], self.expression()))
                self.i = saved
        return self.make_node("expression", (self.expression(),))

    def declaration(self, mutable):
        name = self.expect("IDENT", "Expected variable name").value
        self.expect("=", "Expected '=' after variable name")
        return self.make_node("declare", (name, self.expression(), mutable))

    def block(self):
        self.expect("{", "Expected '{' to start block")
        self.separators()
        statements = []
        while not self.check("}", "EOF"):
            statements.append(self.statement())
            separated = self.separators()
            if not self.check("}", "EOF") and not separated:
                raise ParseError("kudu aya garis anyar antara pernyataan", self.peek())
        self.expect("}", "Expected '}' to close block")
        return self.make_node("block", (statements,))

    def expression(self): return self.logical_or()
    def logical_or(self):
        node = self.logical_and()
        while self.check("ATAWA"):
            operator_token = self.take()
            self.separators()
            node = self.make_node("binary", (node, "atawa", self.logical_and()), operator_token)
        return node
    def logical_and(self):
        node = self.equality()
        while self.check("JEUNG"):
            operator_token = self.take()
            self.separators()
            node = self.make_node("binary", (node, "jeung", self.equality()), operator_token)
        return node
    def equality(self):
        node = self.comparison()
        while self.check("==", "!="):
            operator_token = self.take()
            self.separators()
            op = operator_token.kind
            node = self.make_node("binary", (node, op, self.comparison()), operator_token)
        return node
    def comparison(self):
        node = self.term()
        while self.check("<", "<=", ">", ">="):
            operator_token = self.take()
            self.separators()
            op = operator_token.kind
            node = self.make_node("binary", (node, op, self.term()), operator_token)
        return node
    def term(self):
        node = self.factor()
        while self.check("+", "-"):
            operator_token = self.take()
            self.separators()
            op = operator_token.kind
            node = self.make_node("binary", (node, op, self.factor()), operator_token)
        return node
    def factor(self):
        node = self.unary()
        while self.check("*", "/", "%"):
            operator_token = self.take()
            self.separators()
            op = operator_token.kind
            node = self.make_node("binary", (node, op, self.unary()), operator_token)
        return node
    def unary(self):
        if self.check("-", "!", "TEU"):
            operator_token = self.take()
            self.separators()
            return self.make_node("unary", (operator_token.kind, self.unary()), operator_token)
        return self.call()
    def call(self):
        node = self.primary()
        while True:
            if self.match("("):
                self.separators()
                args = []
                if not self.check(")"):
                    args.append(self.expression())
                    self.separators()
                    while self.match(","):
                        self.separators()
                        args.append(self.expression())
                        self.separators()
                self.expect(")")
                node = self.make_node("call", (node, args))
            elif self.match("["):
                self.separators()
                index = self.expression()
                self.separators()
                self.expect("]")
                node = self.make_node("index", (node, index))
            else:
                break
        return node
    def primary(self):
        t = self.take()
        if t.kind in ("NUMBER", "STRING"): return self.make_node("literal", (t.value,))
        if t.kind == "TRUE": return self.make_node("literal", (True,))
        if t.kind == "FALSE": return self.make_node("literal", (False,))
        if t.kind == "NULL": return self.make_node("literal", (None,))
        if t.kind == "IDENT": return self.make_node("variable", (t.value,))
        if t.kind == "[":
            items = []
            self.separators()
            if not self.check("]"):
                items.append(self.expression())
                self.separators()
                while self.match(","):
                    self.separators()
                    if self.check("]"): break
                    items.append(self.expression())
                    self.separators()
            self.expect("]")
            return self.make_node("list", (items,))
        if t.kind == "{":
            pairs = []
            self.separators()
            if not self.check("}"):
                while True:
                    key = self.expression()
                    self.expect(":", "Expected ':' between dictionary key and value")
                    self.separators()
                    value = self.expression()
                    pairs.append((key, value))
                    self.separators()
                    if not self.match(","): break
                    self.separators()
                    if self.check("}"): break
            self.expect("}")
            return self.make_node("dict", (pairs,))
        if t.kind == "(":
            self.separators()
            node = self.expression()
            self.separators()
            self.expect(")")
            return node
        raise ParseError(f"Expected expression, got {t.kind}", t)

def parse(source):
    return Parser(Lexer(source).scan(), source.splitlines()).parse()
