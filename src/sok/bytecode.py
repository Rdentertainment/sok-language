"""Experimental SOK bytecode compiler and stack-based virtual machine.

This is a bootstrap prototype: the VM is currently implemented in Python.
It deliberately supports a documented subset while native runtime work is pending.
"""
from dataclasses import dataclass
from .parser import Node, parse


class BytecodeCompileError(Exception):
    """Raised when a valid SOK AST uses a feature not yet supported by the VM."""


class BytecodeRuntimeError(Exception):
    """Raised when bytecode execution fails."""


@dataclass
class Binding:
    value: object
    mutable: bool


@dataclass
class Frame:
    scopes: list

    @classmethod
    def create(cls):
        return cls([{}])

    def define(self, name, value, mutable):
        if name in self.scopes[-1]:
            raise BytecodeRuntimeError(f"'{name}' geus didefinisikeun")
        self.scopes[-1][name] = Binding(value, mutable)

    def find(self, name):
        for scope in reversed(self.scopes):
            if name in scope:
                return scope[name]
        raise BytecodeRuntimeError(f"Variabel '{name}' teu kapanggih")

    def assign(self, name, value):
        binding = self.find(name)
        if not binding.mutable:
            raise BytecodeRuntimeError(f"'{name}' teu bisa dirobah sabab make tetep")
        binding.value = value


class Compiler:
    """Compile the currently supported AST subset into stack instructions."""

    def __init__(self):
        self.code = []

    def emit(self, op, *args):
        self.code.append((op, *args))
        return len(self.code) - 1

    def patch(self, index, target):
        instruction = self.code[index]
        self.code[index] = (*instruction[:-1], target)

    def compile(self, source):
        self.code = []
        tree = parse(source)
        self.statement(tree)
        self.emit("HALT")
        return list(self.code)

    def statement(self, node):
        kind, values = node.kind, node.values
        if kind == "block":
            for child in values[0]:
                self.statement(child)
        elif kind == "print":
            self.expression(values[0])
            self.emit("PRINT")
        elif kind == "expression":
            self.expression(values[0])
            self.emit("POP")
        elif kind == "declare":
            name, expression, mutable = values
            self.expression(expression)
            self.emit("DEFINE", name, mutable)
        elif kind == "assign":
            self.expression(values[1])
            self.emit("STORE", values[0])
        elif kind == "if":
            condition, yes, no = values
            self.expression(condition)
            false_jump = self.emit("JUMP_IF_FALSE", None)
            self.emit("ENTER_SCOPE")
            self.statement(yes)
            self.emit("EXIT_SCOPE")
            if no is not None:
                end_jump = self.emit("JUMP", None)
                self.patch(false_jump, len(self.code))
                self.emit("ENTER_SCOPE")
                self.statement(no)
                self.emit("EXIT_SCOPE")
                self.patch(end_jump, len(self.code))
            else:
                self.patch(false_jump, len(self.code))
        else:
            raise BytecodeCompileError(
                f"VM prototype can compile statement '{kind}' yeti can"
            )

    def expression(self, node):
        kind, values = node.kind, node.values
        if kind == "literal":
            self.emit("CONST", values[0])
        elif kind == "variable":
            self.emit("LOAD", values[0])
        elif kind == "unary":
            operator, child = values
            self.expression(child)
            self.emit("NEG" if operator == "-" else "NOT")
        elif kind == "binary":
            left, operator, right = values
            if operator in ("jeung", "atawa"):
                self.expression(left)
                self.emit("TO_BOOL")
                self.emit("DUP")
                jump = self.emit("JUMP_IF_FALSE" if operator == "jeung" else "JUMP_IF_TRUE", None)
                self.emit("POP")
                self.expression(right)
                self.emit("TO_BOOL")
                self.patch(jump, len(self.code))
            else:
                self.expression(left)
                self.expression(right)
                self.emit("BINARY", operator)
        else:
            raise BytecodeCompileError(
                f"VM prototype can compile expression '{kind}' yeti can"
            )


class VirtualMachine:
    """Small stack VM for the experimental SOK bytecode format."""

    def __init__(self, output=print):
        self.output = output

    def run(self, code):
        stack = []
        frame = Frame.create()
        ip = 0
        while ip < len(code):
            instruction = code[ip]
            op, args = instruction[0], instruction[1:]
            ip += 1
            try:
                if op == "HALT":
                    return None
                if op == "CONST":
                    stack.append(args[0])
                elif op == "LOAD":
                    stack.append(frame.find(args[0]).value)
                elif op == "DEFINE":
                    frame.define(args[0], stack.pop(), args[1])
                elif op == "STORE":
                    frame.assign(args[0], stack.pop())
                elif op == "PRINT":
                    self.output(stack.pop())
                elif op == "POP":
                    stack.pop()
                elif op == "ENTER_SCOPE":
                    frame.scopes.append({})
                elif op == "EXIT_SCOPE":
                    frame.scopes.pop()
                elif op == "DUP":
                    stack.append(stack[-1])
                elif op == "TO_BOOL":
                    stack.append(bool(stack.pop()))
                elif op == "NOT":
                    stack.append(not stack.pop())
                elif op == "NEG":
                    value = stack.pop()
                    if not isinstance(value, (int, float)) or isinstance(value, bool):
                        raise BytecodeRuntimeError("operator '-' ngan narima angka")
                    stack.append(-value)
                elif op in ("JUMP_IF_FALSE", "JUMP_IF_TRUE"):
                    value = stack.pop()
                    if bool(value) == (op == "JUMP_IF_TRUE"):
                        ip = args[0]
                elif op == "JUMP":
                    ip = args[0]
                elif op == "BINARY":
                    right, left = stack.pop(), stack.pop()
                    operations = {
                        "+": lambda: left + right, "-": lambda: left - right,
                        "*": lambda: left * right, "/": lambda: left / right,
                        "%": lambda: left % right, "==": lambda: left == right,
                        "!=": lambda: left != right, "<": lambda: left < right,
                        "<=": lambda: left <= right, ">": lambda: left > right,
                        ">=": lambda: left >= right,
                    }
                    if args[0] not in operations:
                        raise BytecodeRuntimeError(f"operator teu dipikawanoh: {args[0]}")
                    stack.append(operations[args[0]]())
                else:
                    raise BytecodeRuntimeError(f"opcode teu dipikawanoh: {op}")
            except BytecodeRuntimeError:
                raise
            except (ArithmeticError, TypeError, IndexError, KeyError) as exc:
                raise BytecodeRuntimeError(str(exc)) from exc
        return None


def run(source, output=print):
    """Compile and execute a SOK source string with the prototype VM."""
    return VirtualMachine(output).run(Compiler().compile(source))
