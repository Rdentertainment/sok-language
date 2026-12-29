"""Experimental host-only bootstrap for the SOK-written symbolic VM.

This adapter is intentionally separate from the stable reference interpreter API.
It is an embedding primitive, not a sandbox for arbitrary Python code.
"""
from __future__ import annotations

import hashlib
import hmac

from .interpreter import Environment, Function, Interpreter, ReturnSignal
from .parser import parse


class ExperimentalVMHostError(RuntimeError):
    """Stable error category for the experimental host boundary."""

    def __init__(self, code: str, message: str):
        self.code = code
        super().__init__(f"{code}: {message}")


class _TrustedVMHandle:
    __slots__ = ("owner", "interpreter", "entrypoint", "active")

    def __init__(self, owner, interpreter, entrypoint):
        self.owner = owner
        self.interpreter = interpreter
        self.entrypoint = entrypoint
        self.active = True


class ExperimentalSOKVMHost:
    """Host-owned runner for one digest-pinned SOK VM artifact.

    The expected digest must come from an independently reviewed host/package
    input. Never derive it from the artifact passed to :meth:`bootstrap`.
    The returned handle is deliberately not exposed to SOK guest environments.
    """

    def __init__(self, pinned_sha256: str):
        if not isinstance(pinned_sha256, str) or len(pinned_sha256) != 64:
            raise ExperimentalVMHostError(
                "TRUSTED_VM_ARTIFACT_INVALID",
                "a 64-character pinned SHA-256 digest is required",
            )
        try:
            bytes.fromhex(pinned_sha256)
        except ValueError as exc:
            raise ExperimentalVMHostError(
                "TRUSTED_VM_ARTIFACT_INVALID",
                "the pinned SHA-256 digest is malformed",
            ) from exc

        self._pinned_sha256 = pinned_sha256.lower()
        self._owner_token = object()
        self._handle = None

    def bootstrap(self, artifact_bytes: bytes) -> None:
        """Verify and load the exact VM artifact into a private environment."""
        if self._handle is not None:
            raise ExperimentalVMHostError(
                "TRUSTED_VM_BOOTSTRAP_UNAVAILABLE",
                "this host already owns a bootstrapped VM",
            )
        if not isinstance(artifact_bytes, bytes):
            raise ExperimentalVMHostError(
                "TRUSTED_VM_ARTIFACT_INVALID",
                "the VM artifact must be supplied as exact bytes",
            )

        actual_digest = hashlib.sha256(artifact_bytes).hexdigest()
        if not hmac.compare_digest(actual_digest, self._pinned_sha256):
            raise ExperimentalVMHostError(
                "TRUSTED_VM_ARTIFACT_INVALID",
                "the VM artifact digest does not match the pinned digest",
            )

        try:
            source = artifact_bytes.decode("utf-8", errors="strict")
            tree = parse(source)
        except (UnicodeDecodeError, Exception) as exc:
            raise ExperimentalVMHostError(
                "TRUSTED_VM_ARTIFACT_INVALID",
                "the verified VM artifact is not valid SOK source",
            ) from exc

        interpreter = Interpreter(output=lambda _value: None)
        private_environment = Environment(interpreter.global_env)
        try:
            interpreter.execute(tree, private_environment)
            binding = private_environment.values.get("run")
            entrypoint = None if binding is None else binding.value
            if not isinstance(entrypoint, Function) or len(entrypoint.params) != 1:
                raise ExperimentalVMHostError(
                    "TRUSTED_VM_ARTIFACT_INVALID",
                    "the trusted VM must define run(program)",
                )
        except ExperimentalVMHostError:
            raise
        except Exception as exc:
            raise ExperimentalVMHostError(
                "TRUSTED_VM_ARTIFACT_INVALID",
                "the trusted VM could not be evaluated",
            ) from exc

        self._handle = _TrustedVMHandle(
            self._owner_token, interpreter, entrypoint
        )

    def invoke(self, guest_program):
        """Invoke the retained VM entry point with a host-supplied descriptor."""
        handle = self._handle
        if (
            handle is None
            or not handle.active
            or handle.owner is not self._owner_token
        ):
            raise ExperimentalVMHostError(
                "VM_PRIVATE_HANDLE_EXPIRED",
                "no active trusted VM handle belongs to this host",
            )

        local = Environment(handle.entrypoint.closure)
        local.define(handle.entrypoint.params[0], guest_program, True)
        try:
            handle.interpreter.execute(handle.entrypoint.body, local)
        except ReturnSignal as signal:
            return signal.args[0]
        return None

    def release(self) -> None:
        """Revoke the host-owned handle and drop its private environment roots."""
        handle = self._handle
        if handle is None:
            return
        handle.active = False
        handle.entrypoint = None
        handle.interpreter = None
        self._handle = None
