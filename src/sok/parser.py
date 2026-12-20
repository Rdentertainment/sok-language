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

class Parser:
    def __init__(self, tokens):
        self.tokens = tokens
        self.i = 0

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
        while self.match("NEWLINE"): pass

    def parse(self):
        statements = []
        self.separators()
        while not self.check("EOF"):
            statements.append(self.statement())
            self.separators()
        return Node("block", (statements,))

    def statement(self):
        if self.match("TULIS"): return Node("print", (self.expression(),))
        if self.match("TETEP"): return self.declaration(False)
        if self.match("ROBAH"): return self.declaration(True)
        if self.match("MUN"):
            condition = self.expression()
            then = self.block()
            self.separators()
            other = self.block() if self.match("LAIN") else None
            return Node("if", (condition, then, other))
        if self.match("SALILA"):
            condition = self.expression()
            return Node("while", (condition, self.block()))
        if self.match("KEUR"):
            name = self.expect("IDENT", "Expected iteration variable").value
            self.expect("DINA", "Expected 'dina' after iteration variable")
            iterable = self.expression()
            return Node("for", (name, iterable, self.block()))
        if self.match("FUNGSI"):
            name = self.expect("IDENT", "Expected function name").value
            self.expect("(")
            params = []
            if not self.check(")"):
                params.append(self.expect("IDENT").value)
                while self.match(","): params.append(self.expect("IDENT").value)
            self.expect(")")
            return Node("function", (name, params, self.block()))
        if self.match("BALIKEUN"):
            return Node("return", (None if self.check("NEWLINE", "}", "EOF") else self.expression(),))
        if self.check("IDENT"):
            if self.tokens[self.i + 1].kind == "=":
                name = self.take().value
                self.take()
                return Node("assign", (name, self.expression()))
            if self.tokens[self.i + 1].kind == "[":
                saved = self.i
                target = self.expression()
                if self.match("="):
                    if target.kind != "index":
                        raise ParseError("target assignment teu valid", self.tokens[saved])
                    return Node("index_assign", (target.values[0], target.values[1], self.expression()))
                self.i = saved
        return Node("expression", (self.expression(),))

    def declaration(self, mutable):
        name = self.expect("IDENT", "Expected variable name").value
        self.expect("=", "Expected '=' after variable name")
        return Node("declare", (name, self.expression(), mutable))

    def block(self):
        self.expect("{", "Expected '{' to start block")
        self.separators()
        statements = []
        while not self.check("}", "EOF"):
            statements.append(self.statement())
            self.separators()
        self.expect("}", "Expected '}' to close block")
        return Node("block", (statements,))

    def expression(self): return self.equality()
    def equality(self):
        node = self.comparison()
        while self.check("==", "!="):
            op = self.take().kind; node = Node("binary", (node, op, self.comparison()))
        return node
    def comparison(self):
        node = self.term()
        while self.check("<", "<=", ">", ">="):
            op = self.take().kind; node = Node("binary", (node, op, self.term()))
        return node
    def term(self):
        node = self.factor()
        while self.check("+", "-"):
            op = self.take().kind; node = Node("binary", (node, op, self.factor()))
        return node
    def factor(self):
        node = self.unary()
        while self.check("*", "/", "%"):
            op = self.take().kind; node = Node("binary", (node, op, self.unary()))
        return node
    def unary(self):
        if self.check("-", "!"):
            op = self.take().kind
            return Node("unary", (op, self.unary()))
        return self.call()
    def call(self):
        node = self.primary()
        while True:
            if self.match("("):
                args = []
                if not self.check(")"):
                    args.append(self.expression())
                    while self.match(","): args.append(self.expression())
                self.expect(")")
                node = Node("call", (node, args))
            elif self.match("["):
                index = self.expression()
                self.expect("]")
                node = Node("index", (node, index))
            else:
                break
        return node
    def primary(self):
        t = self.take()
        if t.kind in ("NUMBER", "STRING"): return Node("literal", (t.value,))
        if t.kind == "TRUE": return Node("literal", (True,))
        if t.kind == "FALSE": return Node("literal", (False,))
        if t.kind == "NULL": return Node("literal", (None,))
        if t.kind == "IDENT": return Node("variable", (t.value,))
        if t.kind == "[":
            items = []
            if not self.check("]"):
                items.append(self.expression())
                while self.match(","):
                    if self.check("]"): break
                    items.append(self.expression())
            self.expect("]")
            return Node("list", (items,))
        if t.kind == "{":
            pairs = []
            self.separators()
            if not self.check("}"):
                while True:
                    key = self.expression()
                    self.expect(":", "Expected ':' between dictionary key and value")
                    value = self.expression()
                    pairs.append((key, value))
                    self.separators()
                    if not self.match(","): break
                    self.separators()
                    if self.check("}"): break
            self.expect("}")
            return Node("dict", (pairs,))
        if t.kind == "(":
            node = self.expression(); self.expect(")"); return node
        raise ParseError(f"Expected expression, got {t.kind}", t)

def parse(source):
    return Parser(Lexer(source).scan()).parse()
