"""Tree-walking interpreter for the SOK language."""
from dataclasses import dataclass, field
from pathlib import Path
import math
from .parser import Node, parse


def _parse_unbounded_decimal_integer(raw):
    """Parse a decimal integer without Python's configurable digit limit."""
    sign = 1
    digits = raw
    if digits.startswith(("+", "-")):
        if digits[0] == "-":
            sign = -1
        digits = digits[1:]

    if not digits or digits.startswith("_") or digits.endswith("_") or "__" in digits:
        raise ValueError("invalid decimal integer")

    normalized = digits.replace("_", "")
    if not normalized or not normalized.isdecimal():
        raise ValueError("invalid decimal integer")
    if any(
        char == "_" and (
            index == 0
            or index == len(digits) - 1
            or not digits[index - 1].isdecimal()
            or not digits[index + 1].isdecimal()
        )
        for index, char in enumerate(digits)
    ):
        raise ValueError("invalid decimal integer")

    value = 0
    for offset in range(0, len(normalized), 9):
        chunk = normalized[offset:offset + 9]
        value = value * (10 ** len(chunk)) + int(chunk, 10)
    return sign * value


class SOKRuntimeError(Exception):
    """An error raised while executing a valid SOK program."""

    def __init__(self, message, line=None, column=None):
        self.message = message
        self.line = line
        self.column = column
        self.source_line = None
        super().__init__(message)

    def __str__(self):
        if self.line is not None and self.column is not None:
            header = f"SOK runtime error at line {self.line}, column {self.column}: {self.message}"
            if self.source_line is not None:
                pointer = " " * (self.column - 1) + "^"
                return f"{header}\n  {self.source_line}\n  {pointer}"
            return header
        return f"SOK runtime error: {self.message}"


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
            raise SOKRuntimeError(f"'{name}' teu bisa dirobah sabab make tetep")
        binding.value = value


@dataclass
class Function:
    params: list
    body: Node
    closure: Environment
    source_path: Path | None = field(default=None, repr=False, compare=False)
    trusted_context_token: object | None = field(default=None, repr=False, compare=False)


@dataclass(frozen=True)
class BuiltinFunction:
    name: str


class ReturnSignal(Exception):
    """Internal control-flow signal; never exposed as a user error."""


class _OpaqueRuntimeValue:
    """Host-owned VM value; its payload is never exposed to SOK indexing."""

    __slots__ = ("_runtime_token", "_subtype")

    def __init__(self, runtime_token, subtype):
        if runtime_token is None or subtype not in {
            "closure", "environment", "program", "binding"
        }:
            raise ValueError("invalid opaque runtime value")
        self._runtime_token = runtime_token
        self._subtype = subtype

    def __repr__(self):
        return f"<{self._subtype}>"


class _TrustedVMPrivateProbe:
    """Host-created callable available only during one registered VM module load."""

    __slots__ = ("_token", "_opaque_token")

    def __init__(self, token, opaque_token):
        self._token = token
        self._opaque_token = opaque_token


_TRUSTED_VM_PRIVATE_NAME = "__sok_vm_private_probe"
_TRUSTED_VM_PRIVATE_RESULT = "SOK_VM_PRIVATE_OK"


class Interpreter:
    def __init__(self, output=print, *, trusted_vm_module_path=None):
        self.output = output
        self.trusted_vm_module_path = (
            Path(trusted_vm_module_path).resolve()
            if trusted_vm_module_path is not None else None
        )
        if self.trusted_vm_module_path is not None and not self.trusted_vm_module_path.is_file():
            raise ValueError("trusted_vm_module_path must identify an existing file")
        self._trusted_vm_context_token = object()
        self._opaque_runtime_token = object()
        self._active_trusted_vm_context = None
        self.global_env = Environment()
        for name in ("panjang", "konci", "nilai", "jinis", "asupkeun", "cabut", "gedekeun", "leutikkeun", "potong", "mutlak", "buleudkeun", "handap", "luhur", "pangluhurna", "panghandapna", "rapihkeun", "ganti", "aya", "kana_teks", "kana_angka"):
            self.global_env.define(name, BuiltinFunction(name), False)
        self.module_root = Path.cwd().resolve()
        self.current_source_path = None
        self.module_cache = {}
        self.module_loading = []

    def call_builtin(self, function, args):
        name = function.name
        if name == "asupkeun":
            if len(args) != 2:
                raise SOKRuntimeError("'asupkeun' butuh 2 argumen")
            if not isinstance(args[0], list):
                raise SOKRuntimeError("'asupkeun' argumen kahiji kudu list")
            args[0].append(args[1])
            return None
        if name == "cabut":
            if len(args) != 2:
                raise SOKRuntimeError("'cabut' butuh 2 argumen")
            if not isinstance(args[0], list):
                raise SOKRuntimeError("'cabut' argumen kahiji kudu list")
            if not isinstance(args[1], int) or isinstance(args[1], bool):
                raise SOKRuntimeError("'cabut' indeks kudu angka bulat")
            try:
                return args[0].pop(args[1])
            except IndexError as exc:
                raise SOKRuntimeError("Indeks 'cabut' di luar jangkauan") from exc
        if name in ("gedekeun", "leutikkeun"):
            if len(args) != 1:
                raise SOKRuntimeError(f"'{name}' butuh 1 argumen")
            if not isinstance(args[0], str):
                raise SOKRuntimeError(f"'{name}' ngan narima teks")
            return args[0].upper() if name == "gedekeun" else args[0].lower()
        if name == "potong":
            if len(args) != 2:
                raise SOKRuntimeError("'potong' butuh 2 argumen")
            if not all(isinstance(value, str) for value in args):
                raise SOKRuntimeError("'potong' ngan narima dua teks")
            try:
                return args[0].split(args[1])
            except ValueError as exc:
                raise SOKRuntimeError(str(exc)) from exc
        if name in ("mutlak", "buleudkeun", "handap", "luhur"):
            if len(args) != 1:
                raise SOKRuntimeError(f"'{name}' butuh 1 argumen")
            value = args[0]
            if not isinstance(value, (int, float)) or isinstance(value, bool):
                raise SOKRuntimeError(f"'{name}' ngan narima angka")
            try:
                if name == "mutlak":
                    return abs(value)
                if name == "handap":
                    return math.floor(value)
                if name == "luhur":
                    return math.ceil(value)
                # An integer is already exactly rounded. Avoid coercing huge
                # Python integers to float via the half-away-from-zero formula.
                if isinstance(value, int):
                    return value
                return math.floor(value + 0.5) if value >= 0 else math.ceil(value - 0.5)
            except (ValueError, OverflowError) as exc:
                raise SOKRuntimeError(f"Nilai teu bisa diolah ku '{name}'") from exc
        if name in ("pangluhurna", "panghandapna"):
            if len(args) != 1:
                raise SOKRuntimeError(f"'{name}' butuh 1 argumen")
            values = args[0]
            if not isinstance(values, list) or not values:
                raise SOKRuntimeError(f"'{name}' butuh list angka anu teu kosong")
            if any(not isinstance(value, (int, float)) or isinstance(value, bool) for value in values):
                raise SOKRuntimeError(f"'{name}' ngan narima list angka")
            return max(values) if name == "pangluhurna" else min(values)
        if name == "rapihkeun":
            if len(args) != 1:
                raise SOKRuntimeError("'rapihkeun' butuh 1 argumen")
            if not isinstance(args[0], str):
                raise SOKRuntimeError("'rapihkeun' ngan narima teks")
            return args[0].strip()
        if name == "ganti":
            if len(args) != 3:
                raise SOKRuntimeError("'ganti' butuh 3 argumen")
            if not all(isinstance(value, str) for value in args):
                raise SOKRuntimeError("'ganti' ngan narima tilu teks")
            return args[0].replace(args[1], args[2])
        if name == "aya":
            if len(args) != 2:
                raise SOKRuntimeError("'aya' butuh 2 argumen")
            if not all(isinstance(value, str) for value in args):
                raise SOKRuntimeError("'aya' ngan narima dua teks")
            return args[1] in args[0]
        if name == "kana_teks":
            if len(args) != 1:
                raise SOKRuntimeError("'kana_teks' butuh 1 argumen")
            if args[0] is None:
                return "kosong"
            if isinstance(args[0], _OpaqueRuntimeValue):
                return repr(args[0])
            if isinstance(args[0], bool):
                return "leres" if args[0] else "salah"
            if isinstance(args[0], (str, int, float)):
                return str(args[0])
            raise SOKRuntimeError("'kana_teks' ngan narima angka, teks, boolean, atawa kosong")
        if name == "kana_angka":
            if len(args) != 1:
                raise SOKRuntimeError("'kana_angka' butuh 1 argumen")
            if not isinstance(args[0], str):
                raise SOKRuntimeError("'kana_angka' ngan narima teks")
            raw = args[0].strip()
            try:
                return int(raw, 10)
            except ValueError:
                try:
                    return _parse_unbounded_decimal_integer(raw)
                except ValueError:
                    pass
            try:
                value = float(raw)
            except ValueError as exc:
                raise SOKRuntimeError("Teks teu bisa dirobah jadi angka") from exc
            if not math.isfinite(value):
                raise SOKRuntimeError("Angka kudu mangrupa angka anu aya watesna")
            return int(value) if value.is_integer() else value
        if name == "panjang":
            if len(args) != 1:
                raise SOKRuntimeError("'panjang' butuh 1 argumen")
            value = args[0]
            if not isinstance(value, (str, list, dict)):
                raise SOKRuntimeError("'panjang' ngan narima teks, list, atawa kamus")
            return len(value)
        if name in ("konci", "nilai"):
            if len(args) != 1:
                raise SOKRuntimeError(f"'{name}' butuh 1 argumen")
            if isinstance(args[0], _OpaqueRuntimeValue):
                raise SOKRuntimeError("OPAQUE_VALUE_ACCESS")
            if not isinstance(args[0], dict):
                raise SOKRuntimeError(f"'{name}' ngan narima kamus")
            return list(args[0].keys() if name == "konci" else args[0].values())
        if name == "jinis":
            if len(args) != 1:
                raise SOKRuntimeError("'jinis' butuh 1 argumen")
            value = args[0]
            if isinstance(value, bool): return "boolean"
            if value is None: return "kosong"
            if isinstance(value, (int, float)): return "angka"
            if isinstance(value, str): return "teks"
            if isinstance(value, list): return "list"
            if isinstance(value, dict): return "kamus"
            if isinstance(value, _OpaqueRuntimeValue):
                return "fungsi" if value._subtype == "closure" else "opaque"
            if isinstance(value, (Function, BuiltinFunction)): return "fungsi"
            return "teu dipikawanoh"

    def run(self, source, source_path=None):
        self.source_lines = source.splitlines()
        if source_path is not None:
            path = Path(source_path).resolve()
            self.module_root = path.parent
            previous_path = self.current_source_path
            self.current_source_path = path
        else:
            # REPL imports are rooted at the process working directory, even
            # if this interpreter previously executed a file from elsewhere.
            self.module_root = Path.cwd().resolve()
            previous_path = self.current_source_path
            self.current_source_path = self.current_source_path or (self.module_root / "<repl>")
        tree = parse(source)
        try:
            try:
                self.execute(tree, self.global_env)
            except ReturnSignal as exc:
                raise SOKRuntimeError("'balikeun' ngan bisa dipake di jero fungsi") from exc
        finally:
            self.current_source_path = previous_path

    def import_module(self, name, env):
        if self.current_source_path is None:
            raise SOKRuntimeError("Teu bisa nangtukeun lokasi file pikeun modul")

        local_candidate = self.current_source_path.parent / f"{name}.sok"
        # A project-local module always wins. The registered artifact is only a
        # fallback for the designated VM module when no local shadow exists.
        if local_candidate.is_file():
            candidate = local_candidate.resolve()
        elif name == "vm" and self.trusted_vm_module_path is not None:
            candidate = self.trusted_vm_module_path
        else:
            candidate = local_candidate.resolve()

        is_trusted_vm = (
            self.trusted_vm_module_path is not None
            and candidate == self.trusted_vm_module_path
        )
        if not is_trusted_vm:
            try:
                candidate.relative_to(self.module_root)
            except ValueError as exc:
                raise SOKRuntimeError("Lokasi modul kaluar tina diréktori proyék") from exc

        if candidate in self.module_loading:
            chain = " -> ".join(path.stem for path in self.module_loading + [candidate])
            raise SOKRuntimeError(f"Siklus impor modul kapanggih: {chain}")
        module_env = self.module_cache.get(candidate)
        if module_env is None:
            try:
                source = candidate.read_text(encoding="utf-8")
            except OSError as exc:
                raise SOKRuntimeError(f"Modul '{name}' teu kapanggih atawa teu bisa dibaca") from exc
            module_env = Environment(self.global_env)
            if is_trusted_vm:
                module_env.define(
                    _TRUSTED_VM_PRIVATE_NAME,
                    _TrustedVMPrivateProbe(
                        self._trusted_vm_context_token, self._opaque_runtime_token
                    ),
                    False,
                )
            self.module_loading.append(candidate)
            previous_path = self.current_source_path
            previous_context = self._active_trusted_vm_context
            self.current_source_path = candidate
            # Every module starts with its own authority state. An ordinary
            # nested import must suspend a trusted caller's private context.
            self._active_trusted_vm_context = (
                self._trusted_vm_context_token if is_trusted_vm else None
            )
            try:
                tree = parse(source)
                self.execute(tree, module_env)
            finally:
                self.current_source_path = previous_path
                self._active_trusted_vm_context = previous_context
                self.module_loading.pop()
            self.module_cache[candidate] = module_env

        # Never export the private probe binding. An alias may still be copied
        # by trusted source, but it is unusable after the trusted load context
        # ends because every invocation revalidates the active context and path.
        exports = {
            key: binding for key, binding in module_env.values.items()
            if not (is_trusted_vm and key == _TRUSTED_VM_PRIVATE_NAME)
        }
        conflicts = {
            key for key, binding in exports.items()
            if key in env.values and env.values[key] is not binding
        }
        if conflicts:
            names = ", ".join(sorted(conflicts))
            raise SOKRuntimeError(f"Ngaran ti modul '{name}' bentrok: {names}")
        env.values.update(exports)

    def execute(self, node, env):
        try:
            return self._execute(node, env)
        except SOKRuntimeError as exc:
            if exc.line is None:
                exc.line, exc.column = node.line, node.column
                exc.source_line = node.source_line
            raise

    def _execute(self, node, env):
        kind, values = node.kind, node.values
        if kind == "block":
            for statement in values[0]:
                self.execute(statement, env)
        elif kind == "import":
            self.import_module(values[0], env)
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
            if isinstance(target, _OpaqueRuntimeValue):
                raise SOKRuntimeError("OPAQUE_VALUE_ACCESS")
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
            trusted_token = (
                self._trusted_vm_context_token
                if (
                    self._active_trusted_vm_context is self._trusted_vm_context_token
                    and self.current_source_path == self.trusted_vm_module_path
                )
                else None
            )
            env.define(
                name,
                Function(
                    params,
                    body,
                    env,
                    source_path=self.current_source_path,
                    trusted_context_token=trusted_token,
                ),
                False,
            )
        elif kind == "return":
            expression = values[0]
            raise ReturnSignal(None if expression is None else self.evaluate(expression, env))
        else:
            raise SOKRuntimeError(f"Unknown statement: {kind}")

    def evaluate(self, node, env):
        try:
            return self._evaluate(node, env)
        except SOKRuntimeError as exc:
            if exc.line is None:
                exc.line, exc.column = node.line, node.column
                exc.source_line = node.source_line
            raise

    def _evaluate(self, node, env):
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
            if isinstance(target, _OpaqueRuntimeValue):
                raise SOKRuntimeError("OPAQUE_VALUE_ACCESS")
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
            operator = values[1]
            left = self.evaluate(values[0], env)
            if operator == "jeung":
                return bool(left) and bool(self.evaluate(values[2], env))
            if operator == "atawa":
                return bool(left) or bool(self.evaluate(values[2], env))
            right = self.evaluate(values[2], env)
            operations = {
                "+": lambda: left + right, "-": lambda: left - right,
                "*": lambda: left * right, "/": lambda: left / right,
                "%": lambda: left % right, "==": lambda: left == right,
                "!=": lambda: left != right, "<": lambda: left < right,
                "<=": lambda: left <= right, ">": lambda: left > right,
                ">=": lambda: left >= right,
            }
            try:
                return operations[operator]()
            except (TypeError, ZeroDivisionError) as exc:
                raise SOKRuntimeError(str(exc)) from exc
        if kind == "call":
            callee = self.evaluate(values[0], env)
            args = [self.evaluate(arg, env) for arg in values[1]]
            if isinstance(callee, _TrustedVMPrivateProbe):
                if (
                    callee._token is not self._trusted_vm_context_token
                    or self._active_trusted_vm_context is not self._trusted_vm_context_token
                    or self.current_source_path != self.trusted_vm_module_path
                ):
                    raise SOKRuntimeError("Akses operasi internal VM teu diidinan")
                if not args:
                    return _TRUSTED_VM_PRIVATE_RESULT
                if (
                    len(args) == 2
                    and args[0] == "opaque_new"
                    and isinstance(args[1], str)
                    and args[1] in {"closure", "environment", "program", "binding"}
                ):
                    return _OpaqueRuntimeValue(self._opaque_runtime_token, args[1])
                raise SOKRuntimeError("Operasi internal VM teu valid")
            if isinstance(callee, BuiltinFunction):
                return self.call_builtin(callee, args)
            if not isinstance(callee, Function):
                raise SOKRuntimeError("Nu bisa ditelepon lain fungsi")
            if len(args) != len(callee.params):
                raise SOKRuntimeError(f"Butuh {len(callee.params)} argumen, narima {len(args)}")
            local = Environment(callee.closure)
            for name, value in zip(callee.params, args):
                local.define(name, value, True)
            previous_context = self._active_trusted_vm_context
            previous_path = self.current_source_path
            is_trusted_frame = (
                callee.trusted_context_token is self._trusted_vm_context_token
                and callee.source_path == self.trusted_vm_module_path
            )
            # Authority follows the executing function's immutable host-side
            # provenance, not the caller's ambient context.
            self._active_trusted_vm_context = (
                self._trusted_vm_context_token if is_trusted_frame else None
            )
            self.current_source_path = callee.source_path
            try:
                try:
                    self.execute(callee.body, local)
                except ReturnSignal as signal:
                    return signal.args[0]
                return None
            finally:
                self._active_trusted_vm_context = previous_context
                self.current_source_path = previous_path
        raise SOKRuntimeError(f"Unknown expression: {kind}")
