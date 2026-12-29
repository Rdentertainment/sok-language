"""Tests for the experimental SOK-written-VM host bootstrap boundary."""
import hashlib
from pathlib import Path

import pytest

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


def test_host_bootstraps_and_invokes_verified_sok_vm():
    host = _host_for()
    host.bootstrap(VM_ARTIFACT)

    result = host.invoke(_print_program())

    assert result["ok"] is True
    assert result["output"] == ["host-bootstrap-ok"]
    host.release()


def test_missing_or_malformed_pinned_digest_fails_closed():
    for digest in (None, "", "not-a-digest", "0" * 63):
        with pytest.raises(ExperimentalVMHostError) as error:
            ExperimentalSOKVMHost(digest)
        assert error.value.code == "TRUSTED_VM_ARTIFACT_INVALID"


def test_modified_artifact_is_rejected_before_execution():
    host = _host_for()
    modified = VM_ARTIFACT + b"\n# modified after pinning\n"

    with pytest.raises(ExperimentalVMHostError) as error:
        host.bootstrap(modified)

    assert error.value.code == "TRUSTED_VM_ARTIFACT_INVALID"


def test_guest_program_cannot_resolve_trusted_vm_implementation_names():
    host = _host_for()
    host.bootstrap(VM_ARTIFACT)
    guest_program = {
        "version": 1,
        "constants": [],
        "instructions": [
            {"op": "LOAD", "a": "vm_salin_program_descriptor", "b": 0},
            {"op": "POP", "a": 0, "b": 0},
            {"op": "HALT", "a": 0, "b": 0},
        ],
        "prototypes": [],
    }

    result = host.invoke(guest_program)

    assert result["ok"] is False
    assert result["output"] == []
    host.release()


def test_released_or_unbootstrapped_host_cannot_invoke_vm():
    host = _host_for()
    with pytest.raises(ExperimentalVMHostError) as error:
        host.invoke(_empty_program())
    assert error.value.code == "VM_PRIVATE_HANDLE_EXPIRED"

    host.bootstrap(VM_ARTIFACT)
    host.release()
    with pytest.raises(ExperimentalVMHostError) as error:
        host.invoke(_empty_program())
    assert error.value.code == "VM_PRIVATE_HANDLE_EXPIRED"


def test_handle_is_owned_by_its_host_instance():
    first = _host_for()
    second = _host_for()
    first.bootstrap(VM_ARTIFACT)

    with pytest.raises(ExperimentalVMHostError) as error:
        second.invoke(_empty_program())
    assert error.value.code == "VM_PRIVATE_HANDLE_EXPIRED"
    first.release()
