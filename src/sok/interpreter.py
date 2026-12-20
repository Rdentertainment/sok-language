"""Tree-walking interpreter for the SOK language."""
from dataclasses import dataclass
from .parser import Node, parse


class SOKRuntimeError(Exception):
    """An error raised while executing a valid SOK program."""


@dataclass
class Binding:
    value: object
    mutable: bool


class Environment:
    def __init__(self, parent=None):
        self.parent = parent
        self.values = {}

    def define(self, name, value, mutable):
        if name in self.values:
            raise SOKRuntimeError(f"'{name}' geus didefinisikeun")
        self.values[name] = Binding(value, mutable)

    def find(self, name):
        if name in self.values:
            return self.values[name]
        if self.parent is not None:
            return self.parent.find(name)
        raise SOKRuntimeError(f"Variabel '{name}' teu kapanggih")

    def assign(self, name, value):
        binding = self.find(name)
        if not binding.mutable:
            raise SOKRuntimeError(
                f"'{name}' teu bisa dirobah sabab make tetep"
            )
        binding.value = value


@dataclass
class Function:
    params: list
    body: Node
    closure: Environment


class ReturnSignal(Exception):
    """Internal control-flow signal; never exposed as a user error."""


class Interpreter:
    def __init__(self, output=print):
        self.output = output
        self.global_env = Environment()

    def run(self, source):
        tree = parse(source)
        try:
            self.execute(tree, self.global_env)
        except ReturnSignal as exc:
            raise SOKRuntimeError(
                "'balikeun' ngan bisa dipake di jero fungsi"
            ) from exc

    def execute(self, node, env):
        kind, values = node.kind, node.values
        if kind == "block":
            for statement in values[0]:
                self.execute(statement, env)
        elif kind == "print":
            self.output(self.evaluate(values[0], env))
        elif kind == "expression":
            self.evaluate(values[0], env)
        elif kind == "declare":
            name, expression, mutable = values
            env.define(name, self.evaluate(expression, env), mutable)
        elif kind == "assign":
            env.assign(values[0], self.evaluate(values[1], env))
        elif kind == "index_assign":
            target = self.evaluate(values[0], env)
            index = self.evaluate(values[1], env)
            value = self.evaluate(values[2], env)
            if not isinstance(target, (list, dict)):
                raise SOKRuntimeError("Nu bisa dirobah ku indeks ngan list atawa kamus")
            try:
                target[index] = value
            except (TypeError, IndexError) as exc:
                raise SOKRuntimeError(str(exc)) from exc
        elif kind == "if":
            condition, then_branch, else_branch = values
            branch = then_branch if self.evaluate(condition, env) else else_branch
            if branch is not None:
                self.execute(branch, Environment(env))
        elif kind == "while":
            condition, body = values
            while self.evaluate(condition, env):
                self.execute(body, Environment(env))
        elif kind == "for":
            name, iterable_expression, body = values
            iterable = self.evaluate(iterable_expression, env)
            if not isinstance(iterable, (list, str)):
                raise SOKRuntimeError("Nu bisa dipake keur iterasi ngan list atawa teks")
            for item in iterable:
                iteration_env = Environment(env)
                iteration_env.define(name, item, False)
                self.execute(body, iteration_env)
        elif kind == "function":
            name, params, body = values
            env.define(name, Function(params, body, env), False)
        elif kind == "return":
            expression = values[0]
            raise ReturnSignal(
                None if expression is None else self.evaluate(expression, env)
            )
        else:
            raise SOKRuntimeError(f"Unknown statement: {kind}")

    def evaluate(self, node, env):
        kind, values = node.kind, node.values
        if kind == "literal":
            return values[0]
        if kind == "list":
            return [self.evaluate(item, env) for item in values[0]]
        if kind == "dict":
            result = {}
            try:
                for key_node, value_node in values[0]:
                    key = self.evaluate(key_node, env)
                    value = self.evaluate(value_node, env)
                    result[key] = value
            except TypeError as exc:
                raise SOKRuntimeError("Konci kamus kudu bisa dijadikeun konci") from exc
            return result
        if kind == "index":
            target = self.evaluate(values[0], env)
            index = self.evaluate(values[1], env)
            if not isinstance(target, (list, str, dict)):
                raise SOKRuntimeError("Indeks ngan bisa dipake kana list, teks, atawa kamus")
            try:
                return target[index]
            except (TypeError, IndexError, KeyError) as exc:
                raise SOKRuntimeError(str(exc)) from exc
        if kind == "variable":
            return env.find(values[0]).value
        if kind == "unary":
            operator, expression = values
            operand = self.evaluate(expression, env)
            try:
                return -operand if operator == "-" else not operand
            except TypeError as exc:
                raise SOKRuntimeError(str(exc)) from exc
        if kind == "binary":
            left = self.evaluate(values[0], env)
            right = self.evaluate(values[2], env)
            operator = values[1]
            operations = {
                "+": lambda: left + right,
                "-": lambda: left - right,
                "*": lambda: left * right,
                "/": lambda: left / right,
                "%": lambda: left % right,
                "==": lambda: left == right,
                "!=": lambda: left != right,
                "<": lambda: left < right,
                "<=": lambda: left <= right,
                ">": lambda: left > right,
                ">=": lambda: left >= right,
            }
            try:
                return operations[operator]()
            except (TypeError, ZeroDivisionError) as exc:
                raise SOKRuntimeError(str(exc)) from exc
        if kind == "call":
            callee = self.evaluate(values[0], env)
            args = [self.evaluate(arg, env) for arg in values[1]]
            if not isinstance(callee, Function):
                raise SOKRuntimeError("Nu bisa ditelepon lain fungsi")
            if len(args) != len(callee.params):
                raise SOKRuntimeError(
                    f"Butuh {len(callee.params)} argumen, narima {len(args)}"
                )
            local = Environment(callee.closure)
            for name, value in zip(callee.params, args):
                local.define(name, value, True)
            try:
                self.execute(callee.body, local)
            except ReturnSignal as signal:
                return signal.args[0]
            return None
        raise SOKRuntimeError(f"Unknown expression: {kind}")
