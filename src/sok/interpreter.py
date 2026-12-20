"""Tree-walking interpreter for the SOK language."""
from dataclasses import dataclass
from .parser import Node, parse

class SOKRuntimeError(Exception): pass

@dataclass
class Binding:
    value: object
    mutable: bool

class Environment:
    def __init__(self, parent=None):
        self.parent = parent
        self.values = {}
    def define(self, name, value, mutable):
        if name in self.values: raise SOKRuntimeError(f"'{name}' geus didefinisikeun")
        self.values[name] = Binding(value, mutable)
    def find(self, name):
        if name in self.values: return self.values[name]
        if self.parent: return self.parent.find(name)
        raise SOKRuntimeError(f"Variabel '{name}' teu kapanggih")
    def assign(self, name, value):
        binding = self.find(name)
        if not binding.mutable: raise SOKRuntimeError(f"'{name}' teu bisa dirobah sabab make tetep")
        binding.value = value

@dataclass
class Function:
    params: list
    body: Node
    closure: Environment

class ReturnSignal(Exception):
    def __init__(self, value): self.value = value

class Interpreter:
    def __init__(self, output=print):
        self.output = output
        self.global_env = Environment()

    def run(self, source):
        tree = parse(source)
        self.execute(tree, self.global_env)

    def execute(self, node, env):
        kind, v = node.kind, node.values
        if kind == "block":
            for statement in v[0]: self.execute(statement, env)
        elif kind == "print":
            self.output(self.evaluate(v[0], env))
        elif kind == "declare":
            env.define(v[0], self.evaluate(v[1], env), v[2])
        elif kind == "assign":
            env.assign(v[0], self.evaluate(v[1], env))
        elif kind == "if":
            branch = v[1] if self.evaluate(v[0], env) else v[2]
            if branch: self.execute(branch, Environment(env))
        elif kind == "function":
            env.define(v[0], Function(v[1], v[2], env), False)
        elif kind == "return":
            raise ReturnSignal(None if v[0] is None else self.evaluate(v[0], env))
        else:
            raise SOKRuntimeError(f"Unknown statement: {kind}")

    def evaluate(self, node, env):
        kind, v = node.kind, node.values
        if kind == "literal": return v[0]
        if kind == "variable":
            value = env.find(v[0]).value
            return value
        if kind == "unary":
            value = self.evaluate(v[1], env)
            if v[0] == "-": return -value
            return not value
        if kind == "binary":
            left = self.evaluate(v[0], env)
            right = self.evaluate(v[2], env)
            op = v[1]
            try:
                return {"+": lambda: left + right, "-": lambda: left - right,
                        "*": lambda: left * right, "/": lambda: left / right,
                        "%": lambda: left % right, "==": lambda: left == right,
                        "!=": lambda: left != right, "<": lambda: left < right,
                        "<=": lambda: left <= right, ">": lambda: left > right,
                        ">=": lambda: left >= right}[op]()
            except (TypeError, ZeroDivisionError) as exc:
                raise SOKRuntimeError(str(exc)) from exc
        if kind == "call":
            callee = self.evaluate(v[0], env)
            args = [self.evaluate(arg, env) for arg in v[1]]
            if not isinstance(callee, Function):
                raise SOKRuntimeError("Nu bisa ditelepon lain fungsi")
            if len(args) != len(callee.params):
                raise SOKRuntimeError(f"Butuh {len(callee.params)} argumen, narima {len(args)}")
            local = Environment(callee.closure)
            for name, value in zip(callee.params, args): local.define(name, value, True)
            try:
                self.execute(callee.body, local)
            except ReturnSignal as signal:
                return signal.value
            return None
        raise SOKRuntimeError(f"Unknown expression: {kind}")
