"""Tests for the experimental SOK-written-VM host bootstrap boundary."""
import hashlib
from pathlib import Path
import unittest

from sok.experimental_vm_host import (
    ExperimentalSOKVMHost,
    ExperimentalVMHostError,
)


VM_ARTIFACT = (
    Path(__file__).resolve().parents[1] / "runtime" / "vm.sok"
).read_bytes()


def _host_for(artifact=VM_ARTIFACT):
    return ExperimentalSOKVMHost(hashlib.sha256(artifact).hexdigest())


def _print_program():
    return {
        "version": 1,
        "constants": ["host-bootstrap-ok"],
        "instructions": [
            {"op": "CONST", "a": 0, "b": 0},
            {"op": "PRINT", "a": 0, "b": 0},
            {"op": "HALT", "a": 0, "b": 0},
        ],
        "prototypes": [],
    }


class ExperimentalVMHostTests(unittest.TestCase):
    def test_host_bootstraps_and_invokes_verified_sok_vm(self):
        host = _host_for()
        host.bootstrap(VM_ARTIFACT)
        try:
            result = host.invoke(_print_program())
            self.assertIs(result["ok"], True)
            self.assertEqual(result["output"], ["host-bootstrap-ok"])
        finally:
            host.release()

    def test_missing_or_malformed_pinned_digest_fails_closed(self):
        for digest in (None, "", "not-a-digest", "0" * 63, " " * 64):
            with self.subTest(digest=digest):
                with self.assertRaises(ExperimentalVMHostError) as error:
                    ExperimentalSOKVMHost(digest)
                self.assertEqual(
                    error.exception.code, "TRUSTED_VM_ARTIFACT_INVALID"
                )

    def test_modified_artifact_is_rejected_before_execution(self):
        host = _host_for()
        modified = VM_ARTIFACT + b"\n# modified after pinning\n"
        with self.assertRaises(ExperimentalVMHostError) as error:
            host.bootstrap(modified)
        self.assertEqual(
            error.exception.code, "TRUSTED_VM_ARTIFACT_INVALID"
        )

    def test_guest_program_cannot_resolve_trusted_vm_implementation_names(self):
        host = _host_for()
        host.bootstrap(VM_ARTIFACT)
        try:
            for private_name in (
                "run",
                "validasi",
                "vm_salin_program_descriptor",
                "scope_anyar",
            ):
                with self.subTest(private_name=private_name):
                    guest_program = {
                        "version": 1,
                        "constants": [],
                        "instructions": [
                            {"op": "LOAD", "a": private_name, "b": 0},
                            {"op": "POP", "a": 0, "b": 0},
                            {"op": "HALT", "a": 0, "b": 0},
                        ],
                        "prototypes": [],
                    }
                    result = host.invoke(guest_program)
                    self.assertIs(result["ok"], False)
                    self.assertEqual(result["error_code"], "NAME_ERROR")
                    self.assertEqual(result["output"], [])
        finally:
            host.release()

    def test_bootstrap_rejects_non_utf8_artifact_after_digest_verification(self):
        invalid_source = b"\\xff\\xfe"
        host = ExperimentalSOKVMHost(hashlib.sha256(invalid_source).hexdigest())
        with self.assertRaises(ExperimentalVMHostError) as error:
            host.bootstrap(invalid_source)
        self.assertEqual(
            error.exception.code, "TRUSTED_VM_ARTIFACT_INVALID"
        )

    def test_bootstrap_handle_cannot_be_replaced_without_release(self):
        host = _host_for()
        host.bootstrap(VM_ARTIFACT)
        try:
            with self.assertRaises(ExperimentalVMHostError) as error:
                host.bootstrap(VM_ARTIFACT)
            self.assertEqual(
                error.exception.code, "TRUSTED_VM_BOOTSTRAP_UNAVAILABLE"
            )
        finally:
            host.release()

    def test_released_or_unbootstrapped_host_cannot_invoke_vm(self):
        host = _host_for()
        with self.assertRaises(ExperimentalVMHostError) as error:
            host.invoke(_print_program())
        self.assertEqual(error.exception.code, "VM_PRIVATE_HANDLE_EXPIRED")

        host.bootstrap(VM_ARTIFACT)
        host.release()
        with self.assertRaises(ExperimentalVMHostError) as error:
            host.invoke(_print_program())
        self.assertEqual(error.exception.code, "VM_PRIVATE_HANDLE_EXPIRED")

    def test_handle_is_owned_by_its_host_instance(self):
        first = _host_for()
        second = _host_for()
        first.bootstrap(VM_ARTIFACT)
        try:
            with self.assertRaises(ExperimentalVMHostError) as error:
                second.invoke(_print_program())
            self.assertEqual(
                error.exception.code, "VM_PRIVATE_HANDLE_EXPIRED"
            )
        finally:
            first.release()


if __name__ == "__main__":
    unittest.main()
