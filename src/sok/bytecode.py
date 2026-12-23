"""Experimental SOK bytecode compiler and stack-based virtual machine.

The VM remains Python-hosted. This module defines an intentionally explicit
bytecode subset as a stepping stone toward a native runtime.
"""
from dataclasses import dataclass
from .parser import parse


class BytecodeCompileError(Exception):
    """Raised when a valid SOK AST uses a feature not yet supported by the VM."""


class BytecodeRuntimeError(Exception):
    """Raised when bytecode execution fails."""


BYTECODE_FORMAT_VERSION = 1


@dataclass(frozen=True)
class BytecodeProgram:
    """Versioned in-memory bytecode program."""

    version: int
    instructions: tuple
    source_map: tuple = ()


def disassemble(program):
    """Return a stable, human-readable listing of a bytecode program."""
    if not isinstance(program, BytecodeProgram):
        raise TypeError("disassemble butuh BytecodeProgram")
    lines = [f"SOK bytecode v{program.version}"]
    for offset, instruction in enumerate(program.instructions):
        if not isinstance(instruction, tuple) or not instruction:
            raise BytecodeRuntimeError(f"Instruksi teu valid dina offset {offset}")
        opcode, *operands = instruction
        suffix = " " + ", ".join(repr(value) for value in operands) if operands else ""
        lines.append(f"{offset:04d}  {opcode}{suffix}")
    return "\n".join(lines)


@dataclass
class Binding:
    value: object
    mutable: bool


@dataclass
class Frame:
    scopes: list
    parent: object = None

    @classmethod
    def create(cls, parent=None):
        return cls([{}], parent)

    def capture(self):
        # Keep references to lexical scope dictionaries so closures retain
        # bindings after the declaring block exits.
        return Frame(list(self.scopes), self.parent)

    def define(self, name, value, mutable):
        if name in self.scopes[-1]:
            raise BytecodeRuntimeError(f"'{name}' geus didefinisikeun")
        self.scopes[-1][name] = Binding(value, mutable)

    def find(self, name):
        for scope in reversed(self.scopes):
            if name in scope:
                return scope[name]
        if self.parent is not None:
            return self.parent.find(name)
        raise BytecodeRuntimeError(f"Variabel '{name}' teu kapanggih")

    def assign(self, name, value):
        binding = self.find(name)
        if not binding.mutable:
            raise BytecodeRuntimeError(f"'{name}' teu bisa dirobah sabab make tetep")
        binding.value = value


@dataclass
class VMFunction:
    name: str
    params: list
    start: int
    end: int
    closure: Frame


_BUILTINS = {
    "panjang", "konci", "nilai", "jinis", "asupkeun", "cabut",
    "gedekeun", "leutikkeun", "potong", "mutlak", "buleudkeun",
    "handap", "luhur", "pangluhurna", "panghandapna", "rapihkeun",
    "ganti", "aya", "kana_teks", "kana_angka",
}


class Compiler:
    """Compile the supported SOK AST subset into stack instructions."""

    def __init__(self):
        self.code = []
        self.source_map = []
        self.current_node = None

    def emit(self, op, *args):
        self.code.append((op, *args))
        node = self.current_node
        self.source_map.append(
            (node.line, node.column, node.source_line)
            if node is not None else None
        )
        return len(self.code) - 1

    def patch(self, index, target):
        instruction = self.code[index]
        self.code[index] = (*instruction[:-1], target)

    def compile(self, source):
        """Return raw instructions for compatibility with early VM callers."""
        return list(self.compile_program(source).instructions)

    def compile_program(self, source):
        """Compile source into a versioned bytecode program."""
        self.code = []
        self.source_map = []
        self.statement(parse(source))
        self.emit("HALT")
        return BytecodeProgram(
            BYTECODE_FORMAT_VERSION,
            tuple(self.code),
            tuple(self.source_map),
        )

    def statement(self, node):
        self.current_node = node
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
        elif kind == "index_assign":
            target, index, value = values
            self.expression(target)
            self.expression(index)
            self.expression(value)
            self.emit("STORE_INDEX")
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
        elif kind == "while":
            condition, body = values
            start = len(self.code)
            self.expression(condition)
            done = self.emit("JUMP_IF_FALSE", None)
            self.emit("ENTER_SCOPE")
            self.statement(body)
            self.emit("EXIT_SCOPE")
            self.emit("JUMP", start)
            self.patch(done, len(self.code))
        elif kind == "for":
            name, iterable, body = values
            self.expression(iterable)
            self.emit("ITER_START")
            start = len(self.code)
            next_item = self.emit("ITER_NEXT", name, None)
            self.statement(body)
            self.emit("EXIT_SCOPE")
            self.emit("JUMP", start)
            self.patch(next_item, len(self.code))
        elif kind == "function":
            name, params, body = values
            skip_body = self.emit("JUMP", None)
            start = len(self.code)
            self.emit("ENTER_SCOPE")
            self.statement(body)
            self.emit("EXIT_SCOPE")
            self.emit("CONST", None)
            self.emit("RETURN")
            end = len(self.code)
            self.patch(skip_body, end)
            self.emit("MAKE_FUNCTION", name, list(params), start, end)
            self.emit("DEFINE", name, False)
        elif kind == "return":
            expression = values[0]
            if expression is None:
                self.emit("CONST", None)
            else:
                self.expression(expression)
            self.emit("RETURN")
        else:
            raise BytecodeCompileError(
                f"VM prototype can compile statement '{kind}' yeti can"
            )

    def expression(self, node):
        self.current_node = node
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
                jump = self.emit(
                    "JUMP_IF_FALSE" if operator == "jeung" else "JUMP_IF_TRUE",
                    None,
                )
                self.emit("POP")
                self.expression(right)
                self.emit("TO_BOOL")
                self.patch(jump, len(self.code))
            else:
                self.expression(left)
                self.expression(right)
                self.emit("BINARY", operator)
        elif kind == "list":
            for item in values[0]:
                self.expression(item)
            self.emit("BUILD_LIST", len(values[0]))
        elif kind == "dict":
            for key, value in values[0]:
                self.expression(key)
                self.expression(value)
            self.emit("BUILD_DICT", len(values[0]))
        elif kind == "index":
            self.expression(values[0])
            self.expression(values[1])
            self.emit("GET_INDEX")
        elif kind == "call":
            callee, args = values
            self.expression(callee)
            for argument in args:
                self.expression(argument)
            self.emit("CALL", len(args))
        else:
            raise BytecodeCompileError(
                f"VM prototype can compile expression '{kind}' yeti can"
            )


class VirtualMachine:
    """Stack VM for the experimental SOK bytecode format."""

    def __init__(self, output=print):
        self.output = output

    @staticmethod
    def _attach_source_location(error, source_map, offset):
        if offset is None or offset >= len(source_map):
            return
        location = source_map[offset]
        if location is None:
            return
        line, column, source_line = location
        if line is None or column is None:
            return
        error.line = line
        error.column = column
        error.source_line = source_line
        if source_line is not None:
            pointer = " " * max(column - 1, 0) + "^"
            error.args = (
                f"{error} at line {line}, column {column}\n"
                f"{source_line}\n{pointer}",
            )

    def run(self, code):
        from .interpreter import BuiltinFunction, Interpreter

        source_map = ()
        if isinstance(code, BytecodeProgram):
            if code.version != BYTECODE_FORMAT_VERSION:
                raise BytecodeRuntimeError(
                    f"Versi bytecode {code.version} teu dirojong; "
                    f"versi ayeuna {BYTECODE_FORMAT_VERSION}"
                )
            source_map = code.source_map
            code = code.instructions
        if not isinstance(code, (list, tuple)): 
            raise BytecodeRuntimeError("Program bytecode kudu mangrupa runtuyan instruksi")

        stack = []
        frame = Frame.create()
        iterators = []
        calls = []
        builtin_runtime = Interpreter(output=self.output)
        for name in _BUILTINS:
            frame.define(name, BuiltinFunction(name), False)
        ip = 0
        current_offset = None
        while ip < len(code):
            current_offset = ip
            instruction = code[ip]
            op, args = instruction[0], instruction[1:]
            ip += 1
            try:
                if op == "HALT":
                    return None
                if op == "CONST":
                    stack.append(args[0])
                elif op == "LOAD":
                    name = args[0]
                    try:
                        stack.append(frame.find(name).value)
                    except BytecodeRuntimeError:
                        if name in _BUILTINS:
                            stack.append(BuiltinFunction(name))
                        else:
                            raise
                elif op == "DEFINE":
                    frame.define(args[0], stack.pop(), args[1])
                elif op == "MAKE_FUNCTION":
                    name, params, start, end = args
                    stack.append(VMFunction(name, params, start, end, frame.capture()))
                elif op == "STORE":
                    frame.assign(args[0], stack.pop())
                elif op == "PRINT":
                    self.output(stack.pop())
                elif op == "POP":
                    stack.pop()
                elif op == "ENTER_SCOPE":
                    frame.scopes.append({})
                elif op == "EXIT_SCOPE":
                    if len(frame.scopes) == 1:
                        raise BytecodeRuntimeError("Teu bisa kaluar tina scope global")
                    frame.scopes.pop()
                elif op == "DUP":
                    stack.append(stack[-1])
                elif op == "TO_BOOL":
                    stack.append(bool(stack.pop()))
                elif op == "NOT":
                    stack.append(not stack.pop())
                elif op == "NEG":
                    value = stack.pop()
                    if not isinstance(value, (int, float)):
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
                elif op == "BUILD_LIST":
                    count = args[0]
                    items = stack[-count:] if count else []
                    if count:
                        del stack[-count:]
                    stack.append(list(items))
                elif op == "BUILD_DICT":
                    count = args[0]
                    pairs = []
                    for _ in range(count):
                        value = stack.pop()
                        key = stack.pop()
                        pairs.append((key, value))
                    result = {}
                    for key, value in reversed(pairs):
                        result[key] = value
                    stack.append(result)
                elif op == "GET_INDEX":
                    index, target = stack.pop(), stack.pop()
                    if not isinstance(target, (list, str, dict)):
                        raise BytecodeRuntimeError(
                            "Indeks ngan bisa dipake kana list, teks, atawa kamus"
                        )
                    stack.append(target[index])
                elif op == "STORE_INDEX":
                    value, index, target = stack.pop(), stack.pop(), stack.pop()
                    if not isinstance(target, (list, dict)):
                        raise BytecodeRuntimeError(
                            "Nu bisa dirobah ku indeks ngan list atawa kamus"
                        )
                    target[index] = value
                elif op == "ITER_START":
                    iterable = stack.pop()
                    if not isinstance(iterable, (list, str)):
                        raise BytecodeRuntimeError(
                            "Nu bisa dipake keur iterasi ngan list atawa teks"
                        )
                    iterators.append(iter(iterable))
                elif op == "ITER_NEXT":
                    name, end = args
                    try:
                        item = next(iterators[-1])
                    except StopIteration:
                        iterators.pop()
                        ip = end
                    else:
                        frame.scopes.append({})
                        frame.define(name, item, False)
                elif op == "CALL":
                    count = args[0]
                    call_args = stack[-count:] if count else []
                    if count:
                        del stack[-count:]
                    callee = stack.pop()
                    if isinstance(callee, BuiltinFunction):
                        stack.append(builtin_runtime.call_builtin(callee, call_args))
                    elif isinstance(callee, VMFunction):
                        if len(call_args) != len(callee.params):
                            raise BytecodeRuntimeError(
                                f"Butuh {len(callee.params)} argumen, narima {len(call_args)}"
                            )
                        base = len(stack)
                        calls.append((ip, frame, base, len(iterators), callee))
                        frame = Frame.create(callee.closure)
                        for param, value in zip(callee.params, call_args):
                            frame.define(param, value, True)
                        ip = callee.start
                    else:
                        raise BytecodeRuntimeError("Nu bisa ditelepon lain fungsi")
                elif op == "RETURN":
                    if not calls:
                        raise BytecodeRuntimeError("'balikeun' ngan bisa dipake di jero fungsi")
                    value = stack.pop()
                    return_ip, previous_frame, stack_base, iterator_depth, _function = calls.pop()
                    del stack[stack_base:]
                    del iterators[iterator_depth:]
                    frame = previous_frame
                    stack.append(value)
                    ip = return_ip
                else:
                    raise BytecodeRuntimeError(f"opcode teu dipikawanoh: {op}")
            except BytecodeRuntimeError as exc:
                self._attach_source_location(exc, source_map, current_offset)
                raise
            except Exception as exc:
                from .interpreter import SOKRuntimeError
                if isinstance(exc, SOKRuntimeError) or isinstance(
                    exc, (ArithmeticError, TypeError, IndexError, KeyError)
                ):
                    error = BytecodeRuntimeError(str(exc))
                    self._attach_source_location(error, source_map, current_offset)
                    raise error from exc
                raise
        return None


def run(source, output=print):
    """Compile and execute a SOK source string with the prototype VM."""
    return VirtualMachine(output).run(Compiler().compile_program(source))
