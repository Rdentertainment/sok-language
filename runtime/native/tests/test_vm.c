#include "sok_vm.h"
#include "sok_byte_buffer.h"

#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { SokValue values[16]; size_t count; } OutputBuffer;
static void capture(void *context, SokValue value) {
    OutputBuffer *buffer = (OutputBuffer *)context;
    assert(buffer->count < 16U);
    buffer->values[buffer->count++] = value;
}


typedef struct { size_t reads; size_t writes; } FileCapabilityProbe;
static SokVMExecutionCode test_file_read(void *context, const char *path,
                                         size_t path_length, SokByteBuffer **out) {
    FileCapabilityProbe *probe = (FileCapabilityProbe *)context;
    assert(path_length == 9U && memcmp(path, "input.bin", 9U) == 0);
    probe->reads++;
    if (sok_byte_buffer_new(out) != SOK_BYTE_BUFFER_OK) return SOK_VM_OUT_OF_MEMORY;
    if (sok_byte_buffer_append(*out, 0U) != SOK_BYTE_BUFFER_OK ||
        sok_byte_buffer_append(*out, 65U) != SOK_BYTE_BUFFER_OK ||
        sok_byte_buffer_append(*out, 255U) != SOK_BYTE_BUFFER_OK) {
        sok_byte_buffer_release(*out);
        *out = NULL;
        return SOK_VM_OUT_OF_MEMORY;
    }
    return SOK_VM_OK;
}
static SokVMExecutionCode test_file_write(void *context, const char *path,
                                          size_t path_length,
                                          const SokByteBuffer *buffer) {
    FileCapabilityProbe *probe = (FileCapabilityProbe *)context;
    size_t length = 0U;
    uint8_t byte = 0U;
    assert(path_length == 10U && memcmp(path, "output.bin", 10U) == 0);
    assert(sok_byte_buffer_length(buffer, &length) == SOK_BYTE_BUFFER_OK);
    assert(length == 3U);
    assert(sok_byte_buffer_get(buffer, 0U, &byte) == SOK_BYTE_BUFFER_OK && byte == 0U);
    assert(sok_byte_buffer_get(buffer, 1U, &byte) == SOK_BYTE_BUFFER_OK && byte == 65U);
    assert(sok_byte_buffer_get(buffer, 2U, &byte) == SOK_BYTE_BUFFER_OK && byte == 255U);
    probe->writes++;
    return SOK_VM_OK;
}

typedef struct { size_t calls; } ImportProbe;
static bool test_importer(void *context, SokRuntime *runtime,
                          const char *module_name, size_t module_name_length,
                          SokValue importing_environment) {
    ImportProbe *probe = (ImportProbe *)context;
    assert(module_name_length == 4U && memcmp(module_name, "demo", 4U) == 0);
    SokValue name = sok_string(runtime, "loaded", 6U);
    if (sok_value_type(name) != SOK_VALUE_OBJECT) return false;
    probe->calls++;
    return sok_environment_define(runtime, importing_environment, name,
                                  sok_number(42.0));
}

static void test_opaque_program_ownership(void) {
    SokRuntime *owner = sok_runtime_new();
    SokRuntime *foreign = sok_runtime_new();
    assert(owner != NULL && foreign != NULL);

    const SokBytecodeConstant constants[] = {
        { .type = SOK_BC_NUMBER, .number_is_float = false, .as.number = 29.0 }
    };
    const SokBytecodeInstruction instructions[] = {
        { SOK_BC_CONST, 0U, 0U }, { SOK_BC_POP, 0U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation locations[3] = {{0}};
    const SokBytecodeProgram source = {
        SOK_BYTECODE_FORMAT_VERSION, constants, 1U,
        instructions, 3U, NULL, 0U, locations, 3U
    };
    SokBytecodeImage *image = sok_bytecode_image_new(&source);
    assert(image != NULL);

    SokValue program = sok_program_new_with_image(owner, image);
    assert(sok_value_type(program) == SOK_VALUE_OBJECT);
    assert(sok_object_type(program) == SOK_OBJECT_PROGRAM);
    assert(sok_root_push(owner, program));

    SokBytecodeImage *observed_image = NULL;
    assert(!sok_program_image(foreign, program, &observed_image));
    assert(!sok_program_image(owner, sok_null(), &observed_image));

    SokValue environment = sok_environment_new(owner, sok_null());
    assert(sok_root_push(owner, environment));
    assert(!sok_program_image(owner, environment, &observed_image));

    assert(sok_program_image(owner, program, &observed_image));
    assert(observed_image == image);
    const SokBytecodeProgram *observed = sok_bytecode_image_program(observed_image);
    assert(observed != NULL);
    assert(observed->constant_count == 1U);
    assert(observed->instruction_count == 3U);
    assert(observed->constants[0].as.number == 29.0);

    /* The PROGRAM owns an independent image reference after the caller drops
       its reference; the borrowed image remains usable while PROGRAM is rooted. */
    sok_bytecode_image_release(image);
    (void)sok_gc_collect(owner);
    assert(sok_program_image(owner, program, &observed_image));
    observed = sok_bytecode_image_program(observed_image);
    assert(observed != NULL && observed->instructions[0].opcode == SOK_BC_CONST);

    assert(sok_root_pop(owner, 2U));
    (void)sok_gc_collect(owner);
    assert(!sok_program_image(owner, program, &observed_image));

    sok_runtime_destroy(foreign);
    sok_runtime_destroy(owner);
}
typedef struct { SokRuntime *runtime; SokValue program; size_t calls; } ProgramExecutionProbe;
static void collect_during_program_output(void *context, SokValue value) {
    ProgramExecutionProbe *probe = (ProgramExecutionProbe *)context;
    double number = 0.0;
    assert(sok_value_as_number(value, &number) && number == 41.0);
    SokBytecodeImage *image = NULL;
    assert(sok_program_image(probe->runtime, probe->program, &image));
    assert(image != NULL);
    (void)sok_gc_collect(probe->runtime);
    assert(sok_program_image(probe->runtime, probe->program, &image));
    probe->calls++;
}

typedef struct { SokRuntime *runtime; OutputBuffer output; } CollectingOutputProbe;
static void collect_during_closure_output(void *context, SokValue value) {
    CollectingOutputProbe *probe = (CollectingOutputProbe *)context;
    assert(probe->output.count < 16U);
    probe->output.values[probe->output.count++] = value;
    (void)sok_gc_collect(probe->runtime);
}

static void test_closure_executes_from_origin_image_after_owner_collection(void) {
    SokRuntime *runtime = sok_runtime_new();
    assert(runtime != NULL);

    const SokBytecodeConstant origin_constants[] = {
        { .type = SOK_BC_NUMBER, .as.number = 40.0 },
        { .type = SOK_BC_STRING, .as.string = { "x", 1U } },
        { .type = SOK_BC_STRING, .as.string = { "read_x", 6U } },
        { .type = SOK_BC_NUMBER, .as.number = 2.0 },
        { .type = SOK_BC_STRING, .as.string = { "+", 1U } }
    };
    const SokBytecodePrototype origin_prototypes[] = {
        { 2U, NULL, 0U, 3U, 9U }
    };
    const SokBytecodeInstruction origin_code[] = {
        { SOK_BC_CONST, 0U, 0U }, { SOK_BC_DEFINE, 1U, 1U },
        { SOK_BC_JUMP, 9U, 0U },
        { SOK_BC_ENTER_SCOPE, 0U, 0U },
        { SOK_BC_LOAD, 1U, 0U }, { SOK_BC_CONST, 3U, 0U },
        { SOK_BC_BINARY, 4U, 0U },
        { SOK_BC_EXIT_SCOPE, 0U, 0U }, { SOK_BC_RETURN, 0U, 0U },
        { SOK_BC_MAKE_FUNCTION, 0U, 0U },
        { SOK_BC_DEFINE, 2U, 0U }, { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation origin_locations[12] = {{0}};
    const SokBytecodeProgram origin_source = {
        SOK_BYTECODE_FORMAT_VERSION, origin_constants, 5U,
        origin_code, 12U, origin_prototypes, 1U, origin_locations, 12U
    };

    SokBytecodeImage *origin_image = sok_bytecode_image_new(&origin_source);
    assert(origin_image != NULL);
    SokValue origin_program = sok_program_new_with_image(runtime, origin_image);
    assert(sok_value_type(origin_program) == SOK_VALUE_OBJECT);
    assert(sok_object_type(origin_program) == SOK_OBJECT_PROGRAM);
    sok_bytecode_image_release(origin_image);

    SokValue environment = sok_environment_new(runtime, sok_null());
    assert(sok_value_type(environment) == SOK_VALUE_OBJECT);
    assert(sok_root_push(runtime, environment));
    assert(sok_root_push(runtime, origin_program));

    SokVMResult result = sok_vm_execute_program_in_environment_with_capabilities(
        runtime, origin_program, environment, NULL, NULL, NULL, NULL, NULL);
    assert(result.code == SOK_VM_OK);

    /* The environment now owns the escaped closure. The PROGRAM wrapper can
       be collected; the closure must retain its immutable origin image. */
    assert(sok_root_pop(runtime, 1U));
    (void)sok_gc_collect(runtime);
    assert(!sok_program_image(runtime, origin_program,
                              &(SokBytecodeImage *){ NULL }));

    const SokBytecodeConstant caller_constants[] = {
        { .type = SOK_BC_STRING, .as.string = { "read_x", 6U } }
    };
    const SokBytecodeInstruction caller_code[] = {
        { SOK_BC_LOAD, 0U, 0U }, { SOK_BC_CALL, 0U, 0U },
        { SOK_BC_PRINT, 0U, 0U }, { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation caller_locations[4] = {{0}};
    const SokBytecodeProgram caller_program = {
        SOK_BYTECODE_FORMAT_VERSION, caller_constants, 1U,
        caller_code, 4U, NULL, 0U, caller_locations, 4U
    };

    CollectingOutputProbe output = { runtime, {{{0}}, 0U} };
    result = sok_vm_execute_in_environment(
        runtime, &caller_program, environment, collect_during_closure_output, &output);
    assert(result.code == SOK_VM_OK);
    assert(output.output.count == 1U);
    double returned = 0.0;
    assert(sok_value_as_number(output.output.values[0], &returned));
    assert(returned == 42.0);
    assert(sok_root_depth(runtime) == 1U);

    assert(sok_root_pop(runtime, 1U));
    (void)sok_gc_collect(runtime);
    assert(sok_runtime_object_count(runtime) == 0U);
    sok_runtime_destroy(runtime);
}

static void test_vm_executes_opaque_program(void) {
    SokRuntime *runtime = sok_runtime_new();
    assert(runtime != NULL);
    const SokBytecodeConstant constants[] = {
        { .type = SOK_BC_NUMBER, .number_is_float = false, .as.number = 41.0 }
    };
    const SokBytecodeInstruction instructions[] = {
        { SOK_BC_CONST, 0U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation locations[3] = {{0}};
    const SokBytecodeProgram source = {
        SOK_BYTECODE_FORMAT_VERSION, constants, 1U,
        instructions, 3U, NULL, 0U, locations, 3U
    };
    SokBytecodeImage *image = sok_bytecode_image_new(&source);
    assert(image != NULL);
    SokValue program = sok_program_new_with_image(runtime, image);
    assert(sok_object_type(program) == SOK_OBJECT_PROGRAM);
    sok_bytecode_image_release(image);

    ProgramExecutionProbe probe = { runtime, program, 0U };
    size_t root_base = sok_root_depth(runtime);
    SokVMResult result = sok_vm_execute_program_in_environment_with_capabilities(
        runtime, program, sok_null(), collect_during_program_output, &probe,
        NULL, NULL, NULL);
    assert(result.code == SOK_VM_OK);
    assert(probe.calls == 1U);
    assert(sok_root_depth(runtime) == root_base);

    /* The execution wrapper releases its temporary PROGRAM root on return. */
    (void)sok_gc_collect(runtime);
    assert(!sok_program_image(runtime, program, &(SokBytecodeImage *){ NULL }));
    sok_runtime_destroy(runtime);
}

static void test_trusted_vm_executes_opaque_program(void) {
    SokRuntime *runtime = sok_runtime_new();
    SokVMTrustedModuleContext *trusted = sok_vm_trusted_module_context_new();
    assert(runtime != NULL && trusted != NULL);
    const SokBytecodeConstant constants[] = {
        { .type = SOK_BC_NUMBER, .number_is_float = false, .as.number = 41.0 }
    };
    const SokBytecodeInstruction instructions[] = {
        { SOK_BC_CONST, 0U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation locations[3] = {{0}};
    const SokBytecodeProgram source = {
        SOK_BYTECODE_FORMAT_VERSION, constants, 1U,
        instructions, 3U, NULL, 0U, locations, 3U
    };
    SokBytecodeImage *image = sok_bytecode_image_new(&source);
    assert(image != NULL);
    SokValue program = sok_program_new_with_image(runtime, image);
    assert(sok_object_type(program) == SOK_OBJECT_PROGRAM);
    sok_bytecode_image_release(image);

    ProgramExecutionProbe probe = { runtime, program, 0U };
    size_t root_base = sok_root_depth(runtime);
    SokVMResult result =
        sok_vm_execute_program_in_environment_with_trusted_context(
            runtime, program, sok_null(), collect_during_program_output, &probe,
            NULL, NULL, NULL, trusted);
    assert(result.code == SOK_VM_OK);
    assert(probe.calls == 1U);
    assert(sok_root_depth(runtime) == root_base);

    /* A trusted context is bound to one exact immutable image identity. */
    SokBytecodeImage *other_image = sok_bytecode_image_new(&source);
    assert(other_image != NULL);
    SokValue other_program = sok_program_new_with_image(runtime, other_image);
    assert(sok_object_type(other_program) == SOK_OBJECT_PROGRAM);
    sok_bytecode_image_release(other_image);
    result = sok_vm_execute_program_in_environment_with_trusted_context(
        runtime, other_program, sok_null(), NULL, NULL, NULL, NULL, NULL, trusted);
    assert(result.code == SOK_VM_INVALID_ARGUMENT);
    assert(sok_root_depth(runtime) == root_base);

    sok_vm_trusted_module_context_destroy(trusted);
    sok_runtime_destroy(runtime);
}

static void test_trusted_closure_executes_after_origin_program_collection(void) {
    SokRuntime *runtime = sok_runtime_new();
    SokVMTrustedModuleContext *trusted = sok_vm_trusted_module_context_new();
    assert(runtime != NULL && trusted != NULL);

    const SokBytecodeConstant origin_constants[] = {
        { .type = SOK_BC_STRING,
          .as.string = { "__sok_vm_private_probe", 22U } },
        { .type = SOK_BC_NUMBER, .as.number = 42.0 },
        { .type = SOK_BC_STRING,
          .as.string = { "read_private", 12U } }
    };
    const SokBytecodePrototype origin_prototypes[] = {
        { 2U, NULL, 0U, 1U, 8U }
    };
    const SokBytecodeInstruction origin_code[] = {
        { SOK_BC_JUMP, 8U, 0U },
        { SOK_BC_ENTER_SCOPE, 0U, 0U },
        { SOK_BC_LOAD, 0U, 0U },
        { SOK_BC_CALL, 0U, 0U },
        { SOK_BC_POP, 0U, 0U },
        { SOK_BC_CONST, 1U, 0U },
        { SOK_BC_EXIT_SCOPE, 0U, 0U },
        { SOK_BC_RETURN, 0U, 0U },
        { SOK_BC_MAKE_FUNCTION, 0U, 0U },
        { SOK_BC_DEFINE, 2U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation origin_locations[11] = {{0}};
    const SokBytecodeProgram origin_source = {
        SOK_BYTECODE_FORMAT_VERSION, origin_constants, 3U,
        origin_code, 11U, origin_prototypes, 1U, origin_locations, 11U
    };

    SokBytecodeImage *origin_image = sok_bytecode_image_new(&origin_source);
    assert(origin_image != NULL);
    SokValue origin_program = sok_program_new_with_image(runtime, origin_image);
    assert(sok_object_type(origin_program) == SOK_OBJECT_PROGRAM);
    sok_bytecode_image_release(origin_image);

    SokValue environment = sok_environment_new(runtime, sok_null());
    assert(sok_value_type(environment) == SOK_VALUE_OBJECT);
    assert(sok_root_push(runtime, environment));
    assert(sok_root_push(runtime, origin_program));

    /* Register the exact opaque PROGRAM image as trusted and create an
       escaped closure that needs the private probe when it is later invoked. */
    SokVMResult result =
        sok_vm_execute_program_in_environment_with_trusted_context(
            runtime, origin_program, environment, NULL, NULL,
            NULL, NULL, NULL, trusted);
    assert(result.code == SOK_VM_OK);

    /* The closure and trusted context retain the image; the PROGRAM wrapper
       itself must no longer be required after this point. */
    assert(sok_root_pop(runtime, 1U));
    (void)sok_gc_collect(runtime);
    assert(!sok_program_image(runtime, origin_program,
                              &(SokBytecodeImage *){ NULL }));

    const SokBytecodeConstant caller_constants[] = {
        { .type = SOK_BC_STRING,
          .as.string = { "read_private", 12U } }
    };
    const SokBytecodeInstruction caller_code[] = {
        { SOK_BC_LOAD, 0U, 0U },
        { SOK_BC_CALL, 0U, 0U },
        { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation caller_locations[4] = {{0}};
    const SokBytecodeProgram caller_source = {
        SOK_BYTECODE_FORMAT_VERSION, caller_constants, 1U,
        caller_code, 4U, NULL, 0U, caller_locations, 4U
    };

    CollectingOutputProbe output = { runtime, {{{0}}, 0U} };
    result = sok_vm_execute_in_environment_with_runtime_context(
        runtime, &caller_source, environment,
        collect_during_closure_output, &output,
        NULL, NULL, NULL, trusted);
    assert(result.code == SOK_VM_OK);
    assert(output.output.count == 1U);
    double returned = 0.0;
    assert(sok_value_as_number(output.output.values[0], &returned));
    assert(returned == 42.0);
    assert(sok_root_depth(runtime) == 1U);

    sok_vm_trusted_module_context_destroy(trusted);
    assert(sok_root_pop(runtime, 1U));
    (void)sok_gc_collect(runtime);
    assert(sok_runtime_object_count(runtime) == 0U);
}

static void test_opaque_runtime_ownership(void) {
    SokRuntime *owner = sok_runtime_new();
    SokRuntime *foreign = sok_runtime_new();
    assert(owner != NULL && foreign != NULL);

    SokValue environment = sok_environment_new(owner, sok_null());
    assert(sok_value_type(environment) == SOK_VALUE_OBJECT);
    assert(sok_object_type(environment) == SOK_OBJECT_ENVIRONMENT);
    assert(sok_root_push(owner, environment));

    SokValue name = sok_string(owner, "captured", 8U);
    assert(sok_value_type(name) == SOK_VALUE_OBJECT);
    assert(sok_root_push(owner, name));
    assert(sok_environment_define_binding(owner, environment, name,
                                          sok_integer(73.0), false));

    SokValue closure = sok_closure_new(owner, 17U, environment);
    assert(sok_value_type(closure) == SOK_VALUE_OBJECT);
    assert(sok_object_type(closure) == SOK_OBJECT_CLOSURE);
    assert(sok_root_push(owner, closure));

    /* Accessors reject values owned by another runtime without dereferencing
       caller-supplied object pointers. They also reject the wrong subtype. */
    size_t function_id = 0U;
    SokValue observed_environment = sok_null();
    SokValue observed_value = sok_null();
    assert(!sok_closure_function_id(foreign, closure, &function_id));
    assert(!sok_closure_environment(foreign, closure, &observed_environment));
    assert(!sok_environment_get(foreign, environment, name, &observed_value));
    assert(sok_value_type(sok_environment_new(foreign, environment)) == SOK_VALUE_NULL);
    assert(sok_value_type(sok_closure_new(foreign, 18U, environment)) == SOK_VALUE_NULL);
    assert(!sok_closure_function_id(owner, environment, &function_id));
    assert(!sok_closure_environment(owner, environment, &observed_environment));
    assert(!sok_environment_get(owner, closure, name, &observed_value));

    assert(sok_closure_function_id(owner, closure, &function_id));
    assert(function_id == 17U);

    /* The closure is the only root retained for its captured environment.
       Collection must preserve the full closure -> environment -> binding
       -> value graph and keep typed accessors usable. */
    assert(sok_root_set(owner, 0U, closure)); /* retain closure in the first root slot */
    assert(sok_root_pop(owner, 2U)); /* discard the duplicate closure and name roots */
    (void)sok_gc_collect(owner);
    assert(sok_closure_environment(owner, closure, &observed_environment));
    assert(sok_object_type(observed_environment) == SOK_OBJECT_ENVIRONMENT);
    assert(sok_environment_get(owner, observed_environment, name, &observed_value));
    double captured_number = 0.0;
    assert(sok_value_as_number(observed_value, &captured_number));
    assert(captured_number == 73.0);

    /* Once the final closure root is released, all captured objects are
       collectible and stale aliases are rejected by runtime ownership lookup. */
    assert(sok_root_pop(owner, 1U));
    (void)sok_gc_collect(owner);
    assert(!sok_closure_function_id(owner, closure, &function_id));
    assert(!sok_environment_get(owner, observed_environment, name, &observed_value));

    sok_runtime_destroy(foreign);
    sok_runtime_destroy(owner);
}

int main(void) {
    test_closure_executes_from_origin_image_after_owner_collection();
    test_trusted_closure_executes_after_origin_program_collection();
    test_vm_executes_opaque_program();
    test_trusted_vm_executes_opaque_program();
    test_opaque_runtime_ownership();
    test_opaque_program_ownership();
    SokRuntime *runtime = sok_runtime_new();
    assert(runtime != NULL);
    const SokBytecodeConstant constants[] = {
        { .type = SOK_BC_NUMBER, .number_is_float = false, .as.number = 42.0 },
        { .type = SOK_BC_STRING, .as.string = { "SOK", 3U } },
        { .type = SOK_BC_BOOL, .as.boolean = false },
        { .type = SOK_BC_NUMBER, .as.number = 5.0 },
        { .type = SOK_BC_STRING, .as.string = { "x", 1U } },
        { .type = SOK_BC_NUMBER, .as.number = 7.0 },
        { .type = SOK_BC_STRING, .as.string = { "y", 1U } },
        { .type = SOK_BC_NUMBER, .as.number = 9.0 }
    };
    const SokBytecodeInstruction code[] = {
        { SOK_BC_CONST, 0U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_CONST, 1U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_CONST, 2U, 0U }, { SOK_BC_NOT, 0U, 0U },
        { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_CONST, 3U, 0U }, { SOK_BC_NEG, 0U, 0U },
        { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_CONST, 5U, 0U }, { SOK_BC_DEFINE, 4U, 1U },
        { SOK_BC_LOAD, 4U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_ENTER_SCOPE, 0U, 0U },
        { SOK_BC_CONST, 7U, 0U }, { SOK_BC_DEFINE, 6U, 0U },
        { SOK_BC_LOAD, 4U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_EXIT_SCOPE, 0U, 0U },
        { SOK_BC_CONST, 7U, 0U }, { SOK_BC_STORE, 4U, 0U },
        { SOK_BC_LOAD, 4U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation locations[25] = {{0}};
    const SokBytecodeProgram program = {
        SOK_BYTECODE_FORMAT_VERSION, constants, 8U, code, 25U,
        NULL, 0U, locations, 25U
    };
    OutputBuffer output = {{{0}}, 0U};
    SokVMResult result = sok_vm_execute(runtime, &program, capture, &output);
    assert(result.code == SOK_VM_OK);
    assert(output.count == 7U);

    /* An unknown BINARY operator is a runtime type error, not bad bytecode. */
    {
        const SokBytecodeConstant unsupported_constants[] = {
            { .type = SOK_BC_NUMBER, .number_is_float = false, .as.number = 1.0 },
            { .type = SOK_BC_NUMBER, .number_is_float = false, .as.number = 2.0 },
            { .type = SOK_BC_STRING, .as.string = { "??", 2U } }
        };
        const SokBytecodeInstruction unsupported_code[] = {
            { SOK_BC_CONST, 0U, 0U }, { SOK_BC_CONST, 1U, 0U },
            { SOK_BC_BINARY, 2U, 0U }, { SOK_BC_POP, 0U, 0U },
            { SOK_BC_HALT, 0U, 0U }
        };
        const SokBytecodeSourceLocation unsupported_locations[5] = {{0}};
        const SokBytecodeProgram unsupported_program = {
            SOK_BYTECODE_FORMAT_VERSION, unsupported_constants, 3U,
            unsupported_code, 5U, NULL, 0U, unsupported_locations, 5U
        };
        SokVMResult unsupported_result = sok_vm_execute(
            runtime, &unsupported_program, NULL, NULL);
        assert(unsupported_result.code == SOK_VM_TYPE_ERROR);
        assert(unsupported_result.instruction_offset == 2U);
        assert(unsupported_result.validation_code == SOK_BC_VALID);
    }
    double number = 0.0;
    bool boolean = false;
    const char *bytes = NULL;
    size_t length = 0U;
    assert(sok_value_as_number(output.values[0], &number) && number == 42.0);
    assert(sok_value_is_integer(output.values[0]));
    assert(sok_value_as_string(output.values[1], &bytes, &length));
    assert(length == 3U && memcmp(bytes, "SOK", 3U) == 0);
    assert(sok_value_as_bool(output.values[2], &boolean) && boolean);
    assert(sok_value_as_number(output.values[3], &number) && number == -5.0);
    assert(sok_value_is_integer(output.values[3]));
    assert(sok_value_as_number(output.values[4], &number) && number == 7.0);
    assert(sok_value_as_number(output.values[5], &number) && number == 7.0);
    assert(sok_value_as_number(output.values[6], &number) && number == 9.0);

    /* Separate VM executions can share one caller-owned lexical environment. */
    SokValue shared_environment = sok_environment_new(runtime, sok_null());
    assert(sok_value_type(shared_environment) == SOK_VALUE_OBJECT);
    assert(sok_root_push(runtime, shared_environment));
    const SokBytecodeConstant shared_constants[] = {
        { .type = SOK_BC_NUMBER, .as.number = 31.0 },
        { .type = SOK_BC_STRING, .as.string = { "shared", 6U } }
    };
    const SokBytecodeInstruction define_shared_code[] = {
        { SOK_BC_CONST, 0U, 0U }, { SOK_BC_DEFINE, 1U, 1U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation define_shared_locations[3] = {{0}};
    const SokBytecodeProgram define_shared_program = {
        SOK_BYTECODE_FORMAT_VERSION, shared_constants, 2U,
        define_shared_code, 3U, NULL, 0U, define_shared_locations, 3U
    };
    result = sok_vm_execute_in_environment(runtime, &define_shared_program,
                                           shared_environment, NULL, NULL);
    assert(result.code == SOK_VM_OK);
    const SokBytecodeInstruction read_shared_code[] = {
        { SOK_BC_LOAD, 1U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation read_shared_locations[3] = {{0}};
    const SokBytecodeProgram read_shared_program = {
        SOK_BYTECODE_FORMAT_VERSION, shared_constants, 2U,
        read_shared_code, 3U, NULL, 0U, read_shared_locations, 3U
    };
    OutputBuffer shared_output = {{{0}}, 0U};
    result = sok_vm_execute_in_environment(runtime, &read_shared_program,
                                           shared_environment, capture, &shared_output);
    assert(result.code == SOK_VM_OK && shared_output.count == 1U);
    assert(sok_value_as_number(shared_output.values[0], &number) && number == 31.0);
    assert(sok_root_pop(runtime, 1U));

    assert(sok_root_depth(runtime) == 0U);
    assert(sok_runtime_object_count(runtime) > 0U);
    (void)sok_gc_collect(runtime);
    assert(sok_runtime_object_count(runtime) == 0U);

    /* A host-only context injects the private probe for one VM execution.
     * The escaped closure remains unusable when the context is absent. */
    {
        const SokBytecodeConstant private_constants[] = {
            { .type = SOK_BC_STRING,
              .as.string = { "__sok_vm_private_probe", 22U } }
        };
        const SokBytecodeInstruction private_code[] = {
            { SOK_BC_LOAD, 0U, 0U },
            { SOK_BC_CALL, 0U, 0U },
            { SOK_BC_PRINT, 0U, 0U },
            { SOK_BC_HALT, 0U, 0U }
        };
        const SokBytecodeSourceLocation private_locations[4] = {{0}};
        const SokBytecodeProgram private_program = {
            SOK_BYTECODE_FORMAT_VERSION, private_constants, 1U,
            private_code, 4U, NULL, 0U, private_locations, 4U
        };
        SokValue private_environment = sok_environment_new(runtime, sok_null());
        assert(sok_value_type(private_environment) == SOK_VALUE_OBJECT);
        assert(sok_root_push(runtime, private_environment));
        SokVMTrustedModuleContext *trusted_context =
            sok_vm_trusted_module_context_new();
        assert(trusted_context != NULL);
        OutputBuffer private_output = {{{0}}, 0U};
        result = sok_vm_execute_in_environment_with_trusted_context(
            runtime, &private_program, private_environment, capture,
            &private_output, NULL, NULL, NULL, trusted_context);
        assert(result.code == SOK_VM_OK && private_output.count == 1U);
        assert(sok_value_as_string(private_output.values[0], &bytes, &length));
        assert(length == 17U && memcmp(bytes, "SOK_VM_PRIVATE_OK", 17U) == 0);

        /* A later ordinary execution cannot invoke the escaped private closure. */
        result = sok_vm_execute_in_environment(
            runtime, &private_program, private_environment, NULL, NULL);
        assert(result.code == SOK_VM_IMPORT_ERROR);
        sok_vm_trusted_module_context_destroy(trusted_context);
        assert(sok_root_pop(runtime, 1U));
        (void)sok_gc_collect(runtime);
        assert(sok_runtime_object_count(runtime) == 0U);
    }

    const SokBytecodeInstruction malformed_code[] = {
        { SOK_BC_POP, 0U, 0U }, { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation malformed_locations[] = {
        {1U,1U,"pop",3U},{0U,0U,NULL,0U}
    };
    const SokBytecodeProgram malformed = {
        SOK_BYTECODE_FORMAT_VERSION, NULL, 0U, malformed_code, 2U,
        NULL, 0U, malformed_locations, 2U
    };
    result = sok_vm_execute(runtime, &malformed, NULL, NULL);
    assert(result.code == SOK_VM_INVALID_BYTECODE);
    assert(result.validation_code == SOK_BC_STACK_UNDERFLOW);

    const SokBytecodeConstant branch_constants[] = {
        { .type = SOK_BC_BOOL, .as.boolean = false },
        { .type = SOK_BC_NUMBER, .as.number = 100.0 },
        { .type = SOK_BC_NUMBER, .as.number = 7.0 },
        { .type = SOK_BC_NUMBER, .as.number = 9.0 }
    };
    const SokBytecodeInstruction conditional_code[] = {
        { SOK_BC_CONST, 0U, 0U },
        { SOK_BC_JUMP_IF_FALSE, 4U, 0U },
        { SOK_BC_CONST, 1U, 0U },
        { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_CONST, 2U, 0U },
        { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation conditional_locations[7] = {{0}};
    const SokBytecodeProgram conditional_program = {
        SOK_BYTECODE_FORMAT_VERSION, branch_constants, 4U,
        conditional_code, 7U, NULL, 0U, conditional_locations, 7U
    };
    OutputBuffer branch_output = {{{0}}, 0U};
    result = sok_vm_execute(runtime, &conditional_program, capture, &branch_output);
    assert(result.code == SOK_VM_OK && branch_output.count == 1U);
    assert(sok_value_as_number(branch_output.values[0], &number) && number == 7.0);

    const SokBytecodeInstruction jump_code[] = {
        { SOK_BC_JUMP, 2U, 0U },
        { SOK_BC_CONST, 1U, 0U },
        { SOK_BC_CONST, 3U, 0U },
        { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation jump_locations[5] = {{0}};
    const SokBytecodeProgram jump_program = {
        SOK_BYTECODE_FORMAT_VERSION, branch_constants, 4U,
        jump_code, 5U, NULL, 0U, jump_locations, 5U
    };
    branch_output.count = 0U;
    result = sok_vm_execute(runtime, &jump_program, capture, &branch_output);
    assert(result.code == SOK_VM_OK && branch_output.count == 1U);
    assert(sok_value_as_number(branch_output.values[0], &number) && number == 9.0);
    assert(sok_root_depth(runtime) == 0U);
    (void)sok_gc_collect(runtime);
    assert(sok_runtime_object_count(runtime) == 0U);

    const SokBytecodeConstant arithmetic_constants[] = {
        { .type = SOK_BC_NUMBER, .as.number = 17.0 },
        { .type = SOK_BC_NUMBER, .as.number = 5.0 },
        { .type = SOK_BC_STRING, .as.string = { "-", 1U } },
        { .type = SOK_BC_STRING, .as.string = { "%", 1U } },
        { .type = SOK_BC_STRING, .as.string = { ">=", 2U } },
        { .type = SOK_BC_STRING, .as.string = { "+", 1U } },
        { .type = SOK_BC_STRING, .as.string = { "halo", 4U } },
        { .type = SOK_BC_STRING, .as.string = { " dunya", 6U } }
    };
    const SokBytecodeInstruction arithmetic_code[] = {
        { SOK_BC_CONST, 0U, 0U }, { SOK_BC_CONST, 1U, 0U },
        { SOK_BC_BINARY, 2U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_CONST, 0U, 0U }, { SOK_BC_CONST, 1U, 0U },
        { SOK_BC_BINARY, 3U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_CONST, 0U, 0U }, { SOK_BC_CONST, 1U, 0U },
        { SOK_BC_BINARY, 4U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_CONST, 6U, 0U }, { SOK_BC_CONST, 7U, 0U },
        { SOK_BC_BINARY, 5U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation arithmetic_locations[17] = {{0}};
    const SokBytecodeProgram arithmetic_program = {
        SOK_BYTECODE_FORMAT_VERSION, arithmetic_constants, 8U,
        arithmetic_code, 17U, NULL, 0U, arithmetic_locations, 17U
    };
    OutputBuffer arithmetic_output = {{{0}}, 0U};
    result = sok_vm_execute(runtime, &arithmetic_program, capture, &arithmetic_output);
    assert(result.code == SOK_VM_OK && arithmetic_output.count == 4U);
    assert(sok_value_as_number(arithmetic_output.values[0], &number) && number == 12.0);
    assert(sok_value_as_number(arithmetic_output.values[1], &number) && number == 2.0);
    assert(sok_value_as_bool(arithmetic_output.values[2], &boolean) && boolean);
    assert(sok_value_as_string(arithmetic_output.values[3], &bytes, &length));
    assert(length == 10U && memcmp(bytes, "halo dunya", 10U) == 0);

    const SokBytecodeConstant zero_constants[] = {
        { .type = SOK_BC_NUMBER, .as.number = 1.0 },
        { .type = SOK_BC_NUMBER, .as.number = 0.0 },
        { .type = SOK_BC_STRING, .as.string = { "/", 1U } }
    };
    const SokBytecodeInstruction zero_code[] = {
        { SOK_BC_CONST, 0U, 0U }, { SOK_BC_CONST, 1U, 0U },
        { SOK_BC_BINARY, 2U, 0U }, { SOK_BC_POP, 0U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation zero_locations[5] = {{0}};
    const SokBytecodeProgram zero_program = {
        SOK_BYTECODE_FORMAT_VERSION, zero_constants, 3U,
        zero_code, 5U, NULL, 0U, zero_locations, 5U
    };
    result = sok_vm_execute(runtime, &zero_program, NULL, NULL);
    assert(result.code == SOK_VM_ARITHMETIC_ERROR);
    assert(sok_root_depth(runtime) == 0U);
    (void)sok_gc_collect(runtime);
    assert(sok_runtime_object_count(runtime) == 0U);


    /* Finite operands whose arithmetic overflows must fail, not leak Inf/NaN. */
    const SokBytecodeConstant overflow_constants[] = {
        { .type = SOK_BC_NUMBER, .number_is_float = true, .as.number = 1.7e308 },
        { .type = SOK_BC_NUMBER, .number_is_float = true, .as.number = 2.0 },
        { .type = SOK_BC_NUMBER, .number_is_float = true, .as.number = 1.0e-308 },
        { .type = SOK_BC_STRING, .as.string = { "+", 1U } },
        { .type = SOK_BC_STRING, .as.string = { "*", 1U } },
        { .type = SOK_BC_STRING, .as.string = { "/", 1U } }
    };
    const uint32_t overflow_left_indices[] = { 0U, 0U, 0U };
    const uint32_t overflow_right_indices[] = { 0U, 1U, 2U };
    const uint32_t overflow_operator_indices[] = { 3U, 4U, 5U };
    const SokBytecodeSourceLocation overflow_locations[5] = {{0}};
    for (size_t i = 0U; i < 3U; i++) {
        const SokBytecodeInstruction overflow_code[] = {
            { SOK_BC_CONST, overflow_left_indices[i], 0U },
            { SOK_BC_CONST, overflow_right_indices[i], 0U },
            { SOK_BC_BINARY, overflow_operator_indices[i], 0U },
            { SOK_BC_POP, 0U, 0U },
            { SOK_BC_HALT, 0U, 0U }
        };
        const SokBytecodeProgram overflow_program = {
            SOK_BYTECODE_FORMAT_VERSION, overflow_constants, 6U,
            overflow_code, 5U, NULL, 0U, overflow_locations, 5U
        };
        result = sok_vm_execute(runtime, &overflow_program, NULL, NULL);
        if (result.code != SOK_VM_ARITHMETIC_ERROR) {
            fprintf(stderr, "overflow case %zu returned VM code %d at offset %zu\\n",
                    i, (int)result.code, result.instruction_offset);
            assert(result.code == SOK_VM_ARITHMETIC_ERROR);
        }
        assert(result.instruction_offset == 2U);
        assert(sok_root_depth(runtime) == 0U);
        (void)sok_gc_collect(runtime);
        assert(sok_runtime_object_count(runtime) == 0U);
    }

    const SokBytecodeConstant collection_constants[] = {
        { .type = SOK_BC_NUMBER, .as.number = 10.0 },
        { .type = SOK_BC_NUMBER, .as.number = 20.0 },
        { .type = SOK_BC_NUMBER, .as.number = 1.0 },
        { .type = SOK_BC_NUMBER, .as.number = -1.0 },
        { .type = SOK_BC_STRING, .as.string = { "nama", 4U } },
        { .type = SOK_BC_STRING, .as.string = { "SOK", 3U } },
        { .type = SOK_BC_STRING, .as.string = { "nilai", 5U } },
        { .type = SOK_BC_NUMBER, .as.number = 99.0 },
        { .type = SOK_BC_STRING, .as.string = { "é", 2U } }
    };
    const SokBytecodeInstruction collection_code[] = {
        { SOK_BC_CONST, 0U, 0U }, { SOK_BC_CONST, 1U, 0U },
        { SOK_BC_BUILD_LIST, 2U, 0U },
        { SOK_BC_DUP, 0U, 0U }, { SOK_BC_CONST, 2U, 0U },
        { SOK_BC_GET_INDEX, 0U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_DUP, 0U, 0U }, { SOK_BC_CONST, 3U, 0U },
        { SOK_BC_GET_INDEX, 0U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_DUP, 0U, 0U }, { SOK_BC_CONST, 2U, 0U },
        { SOK_BC_CONST, 7U, 0U }, { SOK_BC_STORE_INDEX, 0U, 0U },
        { SOK_BC_DUP, 0U, 0U }, { SOK_BC_CONST, 3U, 0U },
        { SOK_BC_GET_INDEX, 0U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_POP, 0U, 0U },
        { SOK_BC_CONST, 4U, 0U }, { SOK_BC_CONST, 5U, 0U },
        { SOK_BC_BUILD_DICT, 1U, 0U },
        { SOK_BC_DUP, 0U, 0U }, { SOK_BC_CONST, 4U, 0U },
        { SOK_BC_GET_INDEX, 0U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_DUP, 0U, 0U }, { SOK_BC_CONST, 6U, 0U },
        { SOK_BC_CONST, 7U, 0U }, { SOK_BC_STORE_INDEX, 0U, 0U },
        { SOK_BC_DUP, 0U, 0U }, { SOK_BC_CONST, 6U, 0U },
        { SOK_BC_GET_INDEX, 0U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_POP, 0U, 0U },
        { SOK_BC_CONST, 8U, 0U }, { SOK_BC_CONST, 3U, 0U },
        { SOK_BC_GET_INDEX, 0U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation collection_locations[41] = {{0}};
    const SokBytecodeProgram collection_program = {
        SOK_BYTECODE_FORMAT_VERSION, collection_constants, 9U,
        collection_code, 41U, NULL, 0U, collection_locations, 41U
    };
    OutputBuffer collection_output = {{{0}}, 0U};
    result = sok_vm_execute(runtime, &collection_program, capture, &collection_output);
    assert(result.code == SOK_VM_OK && collection_output.count == 6U);
    assert(sok_value_as_number(collection_output.values[0], &number) && number == 20.0);
    assert(sok_value_as_number(collection_output.values[1], &number) && number == 20.0);
    assert(sok_value_as_number(collection_output.values[2], &number) && number == 99.0);
    assert(sok_value_as_string(collection_output.values[3], &bytes, &length));
    assert(length == 3U && memcmp(bytes, "SOK", 3U) == 0);
    assert(sok_value_as_number(collection_output.values[4], &number) && number == 99.0);
    assert(sok_value_as_string(collection_output.values[5], &bytes, &length));
    assert(length == 2U && memcmp(bytes, "é", 2U) == 0);
    assert(sok_root_depth(runtime) == 0U);
    (void)sok_gc_collect(runtime);
    assert(sok_runtime_object_count(runtime) == 0U);


    const SokBytecodeConstant iterator_constants[] = {
        { .type = SOK_BC_NUMBER, .as.number = 3.0 },
        { .type = SOK_BC_NUMBER, .as.number = 4.0 },
        { .type = SOK_BC_NUMBER, .as.number = 5.0 },
        { .type = SOK_BC_STRING, .as.string = { "item", 4U } },
        { .type = SOK_BC_STRING, .as.string = { "éx", 3U } }
    };
    const SokBytecodeInstruction list_iterator_code[] = {
        { SOK_BC_CONST, 0U, 0U }, { SOK_BC_CONST, 1U, 0U },
        { SOK_BC_CONST, 2U, 0U }, { SOK_BC_BUILD_LIST, 3U, 0U },
        { SOK_BC_ITER_START, 0U, 0U },
        { SOK_BC_ITER_NEXT, 3U, 10U },
        { SOK_BC_LOAD, 3U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_EXIT_SCOPE, 0U, 0U }, { SOK_BC_JUMP, 5U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation list_iterator_locations[11] = {{0}};
    const SokBytecodeProgram list_iterator_program = {
        SOK_BYTECODE_FORMAT_VERSION, iterator_constants, 5U,
        list_iterator_code, 11U, NULL, 0U, list_iterator_locations, 11U
    };
    OutputBuffer iterator_output = {{{0}}, 0U};
    result = sok_vm_execute(runtime, &list_iterator_program, capture, &iterator_output);
    assert(result.code == SOK_VM_OK && iterator_output.count == 3U);
    assert(sok_value_as_number(iterator_output.values[0], &number) && number == 3.0);
    assert(sok_value_as_number(iterator_output.values[1], &number) && number == 4.0);
    assert(sok_value_as_number(iterator_output.values[2], &number) && number == 5.0);
    assert(sok_root_depth(runtime) == 0U);
    (void)sok_gc_collect(runtime);
    assert(sok_runtime_object_count(runtime) == 0U);

    const SokBytecodeInstruction string_iterator_code[] = {
        { SOK_BC_CONST, 4U, 0U }, { SOK_BC_ITER_START, 0U, 0U },
        { SOK_BC_ITER_NEXT, 3U, 7U },
        { SOK_BC_LOAD, 3U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_EXIT_SCOPE, 0U, 0U }, { SOK_BC_JUMP, 2U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation string_iterator_locations[8] = {{0}};
    const SokBytecodeProgram string_iterator_program = {
        SOK_BYTECODE_FORMAT_VERSION, iterator_constants, 5U,
        string_iterator_code, 8U, NULL, 0U, string_iterator_locations, 8U
    };
    iterator_output.count = 0U;
    result = sok_vm_execute(runtime, &string_iterator_program, capture, &iterator_output);
    assert(result.code == SOK_VM_OK && iterator_output.count == 2U);
    assert(sok_value_as_string(iterator_output.values[0], &bytes, &length));
    assert(length == 2U && memcmp(bytes, "é", 2U) == 0);
    assert(sok_value_as_string(iterator_output.values[1], &bytes, &length));
    assert(length == 1U && memcmp(bytes, "x", 1U) == 0);
    assert(sok_root_depth(runtime) == 0U);
    (void)sok_gc_collect(runtime);
    assert(sok_runtime_object_count(runtime) == 0U);


    const SokBytecodeConstant function_constants[] = {
        { .type = SOK_BC_STRING, .as.string = { "add", 3U } },
        { .type = SOK_BC_STRING, .as.string = { "a", 1U } },
        { .type = SOK_BC_STRING, .as.string = { "b", 1U } },
        { .type = SOK_BC_STRING, .as.string = { "+", 1U } },
        { .type = SOK_BC_NUMBER, .as.number = 5.0 },
        { .type = SOK_BC_NUMBER, .as.number = 7.0 }
    };
    const uint32_t add_parameters[] = { 1U, 2U };
    const SokBytecodePrototype add_prototypes[] = {
        { 0U, add_parameters, 2U, 1U, 7U }
    };
    const SokBytecodeInstruction add_code[] = {
        { SOK_BC_JUMP, 7U, 0U },
        { SOK_BC_ENTER_SCOPE, 0U, 0U },
        { SOK_BC_LOAD, 1U, 0U }, { SOK_BC_LOAD, 2U, 0U },
        { SOK_BC_BINARY, 3U, 0U },
        { SOK_BC_EXIT_SCOPE, 0U, 0U },
        { SOK_BC_RETURN, 0U, 0U },
        { SOK_BC_MAKE_FUNCTION, 0U, 0U },
        { SOK_BC_DEFINE, 0U, 0U },
        { SOK_BC_LOAD, 0U, 0U },
        { SOK_BC_CONST, 4U, 0U }, { SOK_BC_CONST, 5U, 0U },
        { SOK_BC_CALL, 2U, 0U },
        { SOK_BC_PRINT, 0U, 0U }, { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation add_locations[15] = {{0}};
    const SokBytecodeProgram add_program = {
        SOK_BYTECODE_FORMAT_VERSION, function_constants, 6U,
        add_code, 15U, add_prototypes, 1U, add_locations, 15U
    };
    OutputBuffer function_output = {{{0}}, 0U};
    result = sok_vm_execute(runtime, &add_program, capture, &function_output);
    assert(result.code == SOK_VM_OK && function_output.count == 1U);
    assert(sok_value_as_number(function_output.values[0], &number) && number == 12.0);
    assert(sok_root_depth(runtime) == 0U);
    (void)sok_gc_collect(runtime);
    assert(sok_runtime_object_count(runtime) == 0U);

    const SokBytecodeConstant closure_constants[] = {
        { .type = SOK_BC_NUMBER, .as.number = 40.0 },
        { .type = SOK_BC_STRING, .as.string = { "x", 1U } },
        { .type = SOK_BC_STRING, .as.string = { "read_x", 6U } },
        { .type = SOK_BC_NUMBER, .as.number = 2.0 },
        { .type = SOK_BC_STRING, .as.string = { "+", 1U } },
        { .type = SOK_BC_NUMBER, .as.number = 41.0 }
    };
    const SokBytecodePrototype closure_prototypes[] = {
        { 2U, NULL, 0U, 3U, 9U }
    };
    const SokBytecodeInstruction closure_code[] = {
        { SOK_BC_CONST, 0U, 0U }, { SOK_BC_DEFINE, 1U, 1U },
        { SOK_BC_JUMP, 9U, 0U },
        { SOK_BC_ENTER_SCOPE, 0U, 0U },
        { SOK_BC_LOAD, 1U, 0U }, { SOK_BC_CONST, 3U, 0U },
        { SOK_BC_BINARY, 4U, 0U },
        { SOK_BC_EXIT_SCOPE, 0U, 0U }, { SOK_BC_RETURN, 0U, 0U },
        { SOK_BC_MAKE_FUNCTION, 0U, 0U },
        { SOK_BC_DEFINE, 2U, 0U },
        { SOK_BC_CONST, 5U, 0U }, { SOK_BC_STORE, 1U, 0U },
        { SOK_BC_LOAD, 2U, 0U }, { SOK_BC_CALL, 0U, 0U },
        { SOK_BC_PRINT, 0U, 0U }, { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation closure_locations[17] = {{0}};
    const SokBytecodeProgram closure_program = {
        SOK_BYTECODE_FORMAT_VERSION, closure_constants, 6U,
        closure_code, 17U, closure_prototypes, 1U, closure_locations, 17U
    };
    function_output.count = 0U;
    result = sok_vm_execute(runtime, &closure_program, capture, &function_output);
    assert(result.code == SOK_VM_OK && function_output.count == 1U);
    assert(sok_value_as_number(function_output.values[0], &number) && number == 43.0);
    assert(sok_root_depth(runtime) == 0U);
    (void)sok_gc_collect(runtime);
    assert(sok_runtime_object_count(runtime) == 0U);

    const SokBytecodeInstruction arity_code[] = {
        { SOK_BC_JUMP, 7U, 0U },
        { SOK_BC_ENTER_SCOPE, 0U, 0U },
        { SOK_BC_LOAD, 1U, 0U }, { SOK_BC_LOAD, 2U, 0U },
        { SOK_BC_BINARY, 3U, 0U },
        { SOK_BC_EXIT_SCOPE, 0U, 0U }, { SOK_BC_RETURN, 0U, 0U },
        { SOK_BC_MAKE_FUNCTION, 0U, 0U },
        { SOK_BC_DEFINE, 0U, 0U },
        { SOK_BC_LOAD, 0U, 0U }, { SOK_BC_CALL, 0U, 0U },
        { SOK_BC_POP, 0U, 0U }, { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation arity_locations[13] = {{0}};
    const SokBytecodeProgram arity_program = {
        SOK_BYTECODE_FORMAT_VERSION, function_constants, 6U,
        arity_code, 13U, add_prototypes, 1U, arity_locations, 13U
    };
    result = sok_vm_execute(runtime, &arity_program, NULL, NULL);
    assert(result.code == SOK_VM_ARITY_ERROR);
    assert(sok_root_depth(runtime) == 0U);
    (void)sok_gc_collect(runtime);
    assert(sok_runtime_object_count(runtime) == 0U);


    const SokBytecodeConstant builtin_constants[] = {
        { .type = SOK_BC_NUMBER, .as.number = 10.0 },
        { .type = SOK_BC_NUMBER, .as.number = 20.0 },
        { .type = SOK_BC_NUMBER, .as.number = 30.0 },
        { .type = SOK_BC_STRING, .as.string = { "values", 6U } },
        { .type = SOK_BC_STRING, .as.string = { "panjang", 7U } },
        { .type = SOK_BC_STRING, .as.string = { "asupkeun", 8U } },
        { .type = SOK_BC_STRING, .as.string = { "gedekeun", 8U } },
        { .type = SOK_BC_STRING, .as.string = { "aya", 3U } },
        { .type = SOK_BC_STRING, .as.string = { "jinis", 5U } },
        { .type = SOK_BC_STRING, .as.string = { "halo", 4U } },
        { .type = SOK_BC_STRING, .as.string = { "AL", 2U } },
        { .type = SOK_BC_STRING, .as.string = { "l", 1U } },
        { .type = SOK_BC_STRING, .as.string = { "éx", 3U } },
        { .type = SOK_BC_STRING, .as.string = { "kana_teks", 9U } },
        { .type = SOK_BC_BOOL, .as.boolean = true }
    };
    const SokBytecodeInstruction builtin_code[] = {
        { SOK_BC_CONST, 0U, 0U }, { SOK_BC_CONST, 1U, 0U },
        { SOK_BC_BUILD_LIST, 2U, 0U }, { SOK_BC_DEFINE, 3U, 1U },
        { SOK_BC_LOAD, 4U, 0U }, { SOK_BC_LOAD, 3U, 0U },
        { SOK_BC_CALL, 1U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_LOAD, 5U, 0U }, { SOK_BC_LOAD, 3U, 0U },
        { SOK_BC_CONST, 2U, 0U }, { SOK_BC_CALL, 2U, 0U }, { SOK_BC_POP, 0U, 0U },
        { SOK_BC_LOAD, 4U, 0U }, { SOK_BC_LOAD, 3U, 0U },
        { SOK_BC_CALL, 1U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_LOAD, 6U, 0U }, { SOK_BC_CONST, 9U, 0U },
        { SOK_BC_CALL, 1U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_LOAD, 7U, 0U }, { SOK_BC_CONST, 9U, 0U },
        { SOK_BC_CONST, 11U, 0U }, { SOK_BC_CALL, 2U, 0U },
        { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_LOAD, 8U, 0U }, { SOK_BC_LOAD, 3U, 0U },
        { SOK_BC_CALL, 1U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_LOAD, 13U, 0U }, { SOK_BC_CONST, 14U, 0U },
        { SOK_BC_CALL, 1U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_LOAD, 4U, 0U }, { SOK_BC_CONST, 12U, 0U },
        { SOK_BC_CALL, 1U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation builtin_locations[39] = {{0}};
    const SokBytecodeProgram builtin_program = {
        SOK_BYTECODE_FORMAT_VERSION, builtin_constants, 15U,
        builtin_code, 39U, NULL, 0U, builtin_locations, 39U
    };
    OutputBuffer builtin_output = {{{0}}, 0U};
    result = sok_vm_execute(runtime, &builtin_program, capture, &builtin_output);
    assert(result.code == SOK_VM_OK && builtin_output.count == 7U);
    assert(sok_value_as_number(builtin_output.values[0], &number) && number == 2.0);
    assert(sok_value_is_integer(builtin_output.values[0]));
    assert(sok_value_as_number(builtin_output.values[1], &number) && number == 3.0);
    assert(sok_value_as_string(builtin_output.values[2], &bytes, &length));
    assert(length == 4U && memcmp(bytes, "HALO", 4U) == 0);
    assert(sok_value_as_bool(builtin_output.values[3], &boolean) && boolean);
    assert(sok_value_as_string(builtin_output.values[4], &bytes, &length));
    assert(length == 4U && memcmp(bytes, "list", 4U) == 0);
    assert(sok_value_as_string(builtin_output.values[5], &bytes, &length));
    assert(length == 5U && memcmp(bytes, "leres", 5U) == 0);
    assert(sok_value_as_number(builtin_output.values[6], &number) && number == 2.0);
    assert(sok_root_depth(runtime) == 0U);
    (void)sok_gc_collect(runtime);
    assert(sok_runtime_object_count(runtime) == 0U);


    const SokBytecodeConstant more_builtin_constants[] = {
        { .type = SOK_BC_NUMBER, .as.number = 3.0 },
        { .type = SOK_BC_NUMBER, .as.number = 9.0 },
        { .type = SOK_BC_NUMBER, .as.number = 5.0 },
        { .type = SOK_BC_STRING, .as.string = { "nums", 4U } },
        { .type = SOK_BC_STRING, .as.string = { "pangluhurna", 11U } },
        { .type = SOK_BC_STRING, .as.string = { "panghandapna", 12U } },
        { .type = SOK_BC_STRING, .as.string = { "cabut", 5U } },
        { .type = SOK_BC_NUMBER, .as.number = 1.0 },
        { .type = SOK_BC_STRING, .as.string = { "panjang", 7U } },
        { .type = SOK_BC_STRING, .as.string = { "rapihkeun", 9U } },
        { .type = SOK_BC_STRING, .as.string = { "  sok \n", 7U } },
        { .type = SOK_BC_STRING, .as.string = { "potong", 6U } },
        { .type = SOK_BC_STRING, .as.string = { "a-b-c", 5U } },
        { .type = SOK_BC_STRING, .as.string = { "-", 1U } },
        { .type = SOK_BC_STRING, .as.string = { "ganti", 5U } },
        { .type = SOK_BC_STRING, .as.string = { "sok sok", 7U } },
        { .type = SOK_BC_STRING, .as.string = { "sok", 3U } },
        { .type = SOK_BC_STRING, .as.string = { "SOK", 3U } },
        { .type = SOK_BC_STRING, .as.string = { "kana_angka", 10U } },
        { .type = SOK_BC_STRING, .as.string = { "12.5", 4U } },
        { .type = SOK_BC_STRING, .as.string = { "parts", 5U } }
    };
    const SokBytecodeInstruction more_builtin_code[] = {
        { SOK_BC_CONST, 0U, 0U }, { SOK_BC_CONST, 1U, 0U },
        { SOK_BC_CONST, 2U, 0U }, { SOK_BC_BUILD_LIST, 3U, 0U },
        { SOK_BC_DEFINE, 3U, 1U },
        { SOK_BC_LOAD, 4U, 0U }, { SOK_BC_LOAD, 3U, 0U },
        { SOK_BC_CALL, 1U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_LOAD, 5U, 0U }, { SOK_BC_LOAD, 3U, 0U },
        { SOK_BC_CALL, 1U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_LOAD, 6U, 0U }, { SOK_BC_LOAD, 3U, 0U },
        { SOK_BC_CONST, 7U, 0U }, { SOK_BC_CALL, 2U, 0U },
        { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_LOAD, 8U, 0U }, { SOK_BC_LOAD, 3U, 0U },
        { SOK_BC_CALL, 1U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_LOAD, 9U, 0U }, { SOK_BC_CONST, 10U, 0U },
        { SOK_BC_CALL, 1U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_LOAD, 11U, 0U }, { SOK_BC_CONST, 12U, 0U },
        { SOK_BC_CONST, 13U, 0U }, { SOK_BC_CALL, 2U, 0U },
        { SOK_BC_DEFINE, 20U, 1U },
        { SOK_BC_LOAD, 8U, 0U }, { SOK_BC_LOAD, 20U, 0U },
        { SOK_BC_CALL, 1U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_LOAD, 14U, 0U }, { SOK_BC_CONST, 15U, 0U },
        { SOK_BC_CONST, 16U, 0U }, { SOK_BC_CONST, 17U, 0U },
        { SOK_BC_CALL, 3U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_LOAD, 18U, 0U }, { SOK_BC_CONST, 19U, 0U },
        { SOK_BC_CALL, 1U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation more_builtin_locations[46] = {{0}};
    const SokBytecodeProgram more_builtin_program = {
        SOK_BYTECODE_FORMAT_VERSION, more_builtin_constants, 21U,
        more_builtin_code, 46U, NULL, 0U, more_builtin_locations, 46U
    };
    OutputBuffer more_builtin_output = {{{0}}, 0U};
    result = sok_vm_execute(runtime, &more_builtin_program, capture, &more_builtin_output);
    assert(result.code == SOK_VM_OK && more_builtin_output.count == 8U);
    assert(sok_value_as_number(more_builtin_output.values[0], &number) && number == 9.0);
    assert(sok_value_is_integer(more_builtin_output.values[0]));
    assert(sok_value_as_number(more_builtin_output.values[1], &number) && number == 3.0);
    assert(sok_value_is_integer(more_builtin_output.values[1]));
    assert(sok_value_as_number(more_builtin_output.values[2], &number) && number == 9.0);
    assert(sok_value_as_number(more_builtin_output.values[3], &number) && number == 2.0);
    assert(sok_value_as_string(more_builtin_output.values[4], &bytes, &length));
    assert(length == 3U && memcmp(bytes, "sok", 3U) == 0);
    assert(sok_value_as_number(more_builtin_output.values[5], &number) && number == 3.0);
    assert(sok_value_is_integer(more_builtin_output.values[5]));
    assert(sok_value_as_string(more_builtin_output.values[6], &bytes, &length));
    assert(length == 7U && memcmp(bytes, "SOK SOK", 7U) == 0);
    assert(sok_value_as_number(more_builtin_output.values[7], &number) && number == 12.5);
    assert(sok_root_depth(runtime) == 0U);
    (void)sok_gc_collect(runtime);
    assert(sok_runtime_object_count(runtime) == 0U);

    /* A closure created by image A must execute correctly while image B runs. */
    SokValue image_environment = sok_environment_new(runtime, sok_null());
    assert(sok_value_type(image_environment) == SOK_VALUE_OBJECT);
    assert(sok_root_push(runtime, image_environment));
    const SokBytecodeConstant image_a_constants[] = {
        { .type = SOK_BC_STRING, .as.string = { "from_a", 6U } },
        { .type = SOK_BC_NUMBER, .as.number = 77.0 }
    };
    const SokBytecodePrototype image_a_prototypes[] = {
        { 0U, NULL, 0U, 1U, 5U }
    };
    const SokBytecodeInstruction image_a_code[] = {
        { SOK_BC_JUMP, 5U, 0U },
        { SOK_BC_ENTER_SCOPE, 0U, 0U },
        { SOK_BC_CONST, 1U, 0U },
        { SOK_BC_EXIT_SCOPE, 0U, 0U },
        { SOK_BC_RETURN, 0U, 0U },
        { SOK_BC_MAKE_FUNCTION, 0U, 0U },
        { SOK_BC_DEFINE, 0U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation image_a_locations[8] = {{0}};
    const SokBytecodeProgram image_a_program = {
        SOK_BYTECODE_FORMAT_VERSION, image_a_constants, 2U,
        image_a_code, 8U, image_a_prototypes, 1U, image_a_locations, 8U
    };
    result = sok_vm_execute_in_environment(runtime, &image_a_program,
                                            image_environment, NULL, NULL);
    assert(result.code == SOK_VM_OK);
    const SokBytecodeConstant image_b_constants[] = {
        { .type = SOK_BC_STRING, .as.string = { "from_a", 6U } },
        { .type = SOK_BC_NUMBER, .as.number = 88.0 }
    };
    const SokBytecodeInstruction image_b_code[] = {
        { SOK_BC_LOAD, 0U, 0U },
        { SOK_BC_CALL, 0U, 0U },
        { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_CONST, 1U, 0U },
        { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation image_b_locations[6] = {{0}};
    const SokBytecodeProgram image_b_program = {
        SOK_BYTECODE_FORMAT_VERSION, image_b_constants, 2U,
        image_b_code, 6U, NULL, 0U, image_b_locations, 6U
    };
    OutputBuffer cross_image_output = {{{0}}, 0U};
    result = sok_vm_execute_in_environment(runtime, &image_b_program,
                                            image_environment, capture,
                                            &cross_image_output);
    assert(result.code == SOK_VM_OK && cross_image_output.count == 2U);
    assert(sok_value_as_number(cross_image_output.values[0], &number) &&
           number == 77.0);
    assert(sok_value_as_number(cross_image_output.values[1], &number) &&
           number == 88.0);
    assert(sok_root_pop(runtime, 1U));
    assert(sok_root_depth(runtime) == 0U);
    (void)sok_gc_collect(runtime);
    assert(sok_runtime_object_count(runtime) == 0U);

    /* Import bytecode delegates module resolution to a host-provided loader. */
    const SokBytecodeConstant import_constants[] = {
        { .type = SOK_BC_STRING, .as.string = { "demo", 4U } },
        { .type = SOK_BC_STRING, .as.string = { "loaded", 6U } }
    };
    const SokBytecodeInstruction import_code[] = {
        { SOK_BC_IMPORT, 0U, 0U },
        { SOK_BC_LOAD, 1U, 0U },
        { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation import_locations[4] = {{0}};
    const SokBytecodeProgram import_program = {
        SOK_BYTECODE_FORMAT_VERSION, import_constants, 2U,
        import_code, 4U, NULL, 0U, import_locations, 4U
    };
    ImportProbe import_probe = {0U};
    OutputBuffer import_output = {{{0}}, 0U};
    result = sok_vm_execute_in_environment_with_importer(
        runtime, &import_program, sok_null(), capture, &import_output,
        test_importer, &import_probe);
    assert(result.code == SOK_VM_OK && import_probe.calls == 1U);
    assert(import_output.count == 1U);
    assert(sok_value_as_number(import_output.values[0], &number) && number == 42.0);
    result = sok_vm_execute(runtime, &import_program, NULL, NULL);
    assert(result.code == SOK_VM_IMPORT_ERROR);
    assert(sok_root_depth(runtime) == 0U);
    (void)sok_gc_collect(runtime);
    assert(sok_runtime_object_count(runtime) == 0U);

    /* Numeric source kinds survive constants, builtin conversion, and collections. */
    const SokBytecodeConstant numeric_kind_constants[] = {
        { .type = SOK_BC_STRING, .as.string = { "kana_teks", 9U } },
        { .type = SOK_BC_NUMBER, .number_is_float = false, .as.number = 1.0 },
        { .type = SOK_BC_NUMBER, .number_is_float = true, .as.number = 1.0 },
        { .type = SOK_BC_NUMBER, .number_is_float = true, .as.number = 42.5 },
        { .type = SOK_BC_NUMBER, .number_is_float = false, .as.number = 10.0 },
        { .type = SOK_BC_NUMBER, .number_is_float = false, .as.number = 20.0 },
        { .type = SOK_BC_STRING, .as.string = { "1e3", 3U } },
        { .type = SOK_BC_STRING, .as.string = { "kana_angka", 10U } },
        { .type = SOK_BC_STRING, .as.string = { "1E3", 3U } },
        { .type = SOK_BC_STRING, .as.string = { "0x1p3", 5U } },
        { .type = SOK_BC_STRING, .as.string = { "0x1P3", 5U } },
        { .type = SOK_BC_STRING, .as.string = { "0x1e3", 5U } },
        { .type = SOK_BC_STRING, .as.string = { "0xdead", 6U } },
        { .type = SOK_BC_STRING, .as.string = { "9007199254740991", 16U } },
        { .type = SOK_BC_STRING, .as.string = { "9007199254740992", 16U } },
        { .type = SOK_BC_STRING, .as.string = { "-9007199254740991", 17U } },
        { .type = SOK_BC_STRING, .as.string = { "-9007199254740992", 17U } }
    };
    const SokBytecodeInstruction numeric_kind_code[] = {
        { SOK_BC_LOAD, 0U, 0U }, { SOK_BC_CONST, 1U, 0U },
        { SOK_BC_CALL, 1U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_LOAD, 0U, 0U }, { SOK_BC_CONST, 2U, 0U },
        { SOK_BC_CALL, 1U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_LOAD, 0U, 0U }, { SOK_BC_CONST, 3U, 0U },
        { SOK_BC_CALL, 1U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_CONST, 4U, 0U }, { SOK_BC_CONST, 5U, 0U },
        { SOK_BC_BUILD_LIST, 2U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_LOAD, 7U, 0U }, { SOK_BC_CONST, 6U, 0U },
        { SOK_BC_CALL, 1U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_LOAD, 7U, 0U }, { SOK_BC_CONST, 8U, 0U },
        { SOK_BC_CALL, 1U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_LOAD, 7U, 0U }, { SOK_BC_CONST, 9U, 0U },
        { SOK_BC_CALL, 1U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_LOAD, 7U, 0U }, { SOK_BC_CONST, 10U, 0U },
        { SOK_BC_CALL, 1U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_LOAD, 7U, 0U }, { SOK_BC_CONST, 11U, 0U },
        { SOK_BC_CALL, 1U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_LOAD, 7U, 0U }, { SOK_BC_CONST, 12U, 0U },
        { SOK_BC_CALL, 1U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_LOAD, 7U, 0U }, { SOK_BC_CONST, 13U, 0U },
        { SOK_BC_CALL, 1U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_LOAD, 7U, 0U }, { SOK_BC_CONST, 14U, 0U },
        { SOK_BC_CALL, 1U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_LOAD, 7U, 0U }, { SOK_BC_CONST, 15U, 0U },
        { SOK_BC_CALL, 1U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_LOAD, 7U, 0U }, { SOK_BC_CONST, 16U, 0U },
        { SOK_BC_CALL, 1U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation numeric_kind_locations[57] = {{0}};
    const SokBytecodeProgram numeric_kind_program = {
        SOK_BYTECODE_FORMAT_VERSION, numeric_kind_constants, 17U,
        numeric_kind_code, 57U, NULL, 0U, numeric_kind_locations, 57U
    };
    OutputBuffer numeric_kind_output = {{{0}}, 0U};
    result = sok_vm_execute(runtime, &numeric_kind_program, capture,
                            &numeric_kind_output);
    assert(result.code == SOK_VM_OK && numeric_kind_output.count == 14U);
    assert(sok_value_as_string(numeric_kind_output.values[0], &bytes, &length));
    assert(length == 1U && memcmp(bytes, "1", 1U) == 0);
    assert(sok_value_as_string(numeric_kind_output.values[1], &bytes, &length));
    assert(length == 3U && memcmp(bytes, "1.0", 3U) == 0);
    assert(sok_value_as_string(numeric_kind_output.values[2], &bytes, &length));
    assert(length == 4U && memcmp(bytes, "42.5", 4U) == 0);
    SokValue numeric_list = numeric_kind_output.values[3];
    SokValue numeric_item = sok_null();
    assert(sok_list_get(runtime, numeric_list, 0U, &numeric_item));
    assert(sok_value_is_integer(numeric_item));
    assert(sok_list_get(runtime, numeric_list, 1U, &numeric_item));
    assert(sok_value_is_integer(numeric_item));
    const double exponent_values[] = {1000.0, 1000.0, 8.0, 8.0};
    for (size_t i = 0U; i < 4U; i++) {
        SokValue exponent_value = numeric_kind_output.values[4U + i];
        assert(sok_value_as_number(exponent_value, &number));
        assert(number == exponent_values[i]);
        assert(!sok_value_is_integer(exponent_value));
    }
    assert(sok_value_as_number(numeric_kind_output.values[8U], &number));
    assert(number == 483.0);
    assert(sok_value_is_integer(numeric_kind_output.values[8U]));
    assert(sok_value_as_number(numeric_kind_output.values[9U], &number));
    assert(number == 57005.0);
    assert(sok_value_is_integer(numeric_kind_output.values[9U]));
    assert(sok_value_as_number(numeric_kind_output.values[10U], &number));
    assert(number == 9007199254740991.0);
    assert(sok_value_is_integer(numeric_kind_output.values[10U]));
    assert(sok_value_as_number(numeric_kind_output.values[11U], &number));
    assert(number == 9007199254740992.0);
    assert(!sok_value_is_integer(numeric_kind_output.values[11U]));
    assert(sok_value_as_number(numeric_kind_output.values[12U], &number));
    assert(number == -9007199254740991.0);
    assert(sok_value_is_integer(numeric_kind_output.values[12U]));
    assert(sok_value_as_number(numeric_kind_output.values[13U], &number));
    assert(number == -9007199254740992.0);
    assert(!sok_value_is_integer(numeric_kind_output.values[13U]));
    assert(sok_root_depth(runtime) == 0U);
    (void)sok_gc_collect(runtime);
    assert(sok_runtime_object_count(runtime) == 0U);

    /* Embedded NUL bytes must not make strtod accept only a valid prefix. */
    const SokBytecodeConstant embedded_nul_constants[] = {
        { .type = SOK_BC_STRING, .as.string = { "kana_angka", 10U } },
        { .type = SOK_BC_STRING, .as.string = { "1\0junk", 6U } }
    };
    const SokBytecodeInstruction embedded_nul_code[] = {
        { SOK_BC_LOAD, 0U, 0U }, { SOK_BC_CONST, 1U, 0U },
        { SOK_BC_CALL, 1U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation embedded_nul_locations[5] = {{0}};
    const SokBytecodeProgram embedded_nul_program = {
        SOK_BYTECODE_FORMAT_VERSION, embedded_nul_constants, 2U,
        embedded_nul_code, 5U, NULL, 0U, embedded_nul_locations, 5U
    };
    result = sok_vm_execute(runtime, &embedded_nul_program, NULL, NULL);
    assert(result.code == SOK_VM_ARITHMETIC_ERROR);
    assert(result.instruction_offset == 2U);
    assert(sok_root_depth(runtime) == 0U);
    (void)sok_gc_collect(runtime);
    assert(sok_runtime_object_count(runtime) == 0U);


    /* Arithmetic must preserve numeric kinds, including after codec round-trip. */
    const SokBytecodeConstant numeric_arithmetic_constants[] = {
        { .type = SOK_BC_NUMBER, .number_is_float = false, .as.number = 7.0 },
        { .type = SOK_BC_NUMBER, .number_is_float = false, .as.number = 2.0 },
        { .type = SOK_BC_NUMBER, .number_is_float = true, .as.number = 0.5 },
        { .type = SOK_BC_NUMBER, .number_is_float = false, .as.number = 17.0 },
        { .type = SOK_BC_NUMBER, .number_is_float = false, .as.number = -5.0 },
        { .type = SOK_BC_NUMBER, .number_is_float = false, .as.number = 9007199254740991.0 },
        { .type = SOK_BC_NUMBER, .number_is_float = false, .as.number = 1.0 },
        { .type = SOK_BC_NUMBER, .number_is_float = true, .as.number = 2.0 },
        { .type = SOK_BC_STRING, .as.string = { "+", 1U } },
        { .type = SOK_BC_STRING, .as.string = { "-", 1U } },
        { .type = SOK_BC_STRING, .as.string = { "*", 1U } },
        { .type = SOK_BC_STRING, .as.string = { "/", 1U } },
        { .type = SOK_BC_STRING, .as.string = { "%", 1U } },
        { .type = SOK_BC_NUMBER, .number_is_float = false, .as.number = 5.0 }
    };
    const SokBytecodeInstruction numeric_arithmetic_code[] = {
        { SOK_BC_CONST, 0U, 0U }, { SOK_BC_CONST, 1U, 0U },
        { SOK_BC_BINARY, 8U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_CONST, 0U, 0U }, { SOK_BC_CONST, 2U, 0U },
        { SOK_BC_BINARY, 8U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_CONST, 0U, 0U }, { SOK_BC_CONST, 1U, 0U },
        { SOK_BC_BINARY, 11U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_CONST, 3U, 0U }, { SOK_BC_CONST, 13U, 0U },
        { SOK_BC_BINARY, 12U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_CONST, 3U, 0U }, { SOK_BC_NEG, 0U, 0U },
        { SOK_BC_CONST, 13U, 0U }, { SOK_BC_BINARY, 12U, 0U },
        { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_CONST, 3U, 0U }, { SOK_BC_CONST, 4U, 0U },
        { SOK_BC_BINARY, 12U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_CONST, 0U, 0U }, { SOK_BC_CONST, 1U, 0U },
        { SOK_BC_BINARY, 10U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_CONST, 0U, 0U }, { SOK_BC_CONST, 7U, 0U },
        { SOK_BC_BINARY, 9U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_CONST, 5U, 0U }, { SOK_BC_CONST, 6U, 0U },
        { SOK_BC_BINARY, 8U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_CONST, 0U, 0U }, { SOK_BC_NEG, 0U, 0U },
        { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation numeric_arithmetic_locations[41] = {{0}};
    const SokBytecodeProgram numeric_arithmetic_program = {
        SOK_BYTECODE_FORMAT_VERSION, numeric_arithmetic_constants, 14U,
        numeric_arithmetic_code, 41U, NULL, 0U,
        numeric_arithmetic_locations, 41U
    };
    uint8_t *numeric_arithmetic_bytes = NULL;
    size_t numeric_arithmetic_length = 0U;
    assert(sok_bytecode_encode(&numeric_arithmetic_program,
                               &numeric_arithmetic_bytes,
                               &numeric_arithmetic_length).code == SOK_BC_CODEC_OK);
    SokBytecodeCodecResult numeric_codec_result;
    SokBytecodeImage *numeric_decoded = sok_bytecode_decode(
        numeric_arithmetic_bytes, numeric_arithmetic_length,
        &numeric_codec_result);
    assert(numeric_decoded != NULL &&
           numeric_codec_result.code == SOK_BC_CODEC_OK);
    const SokBytecodeProgram *numeric_roundtrip =
        sok_bytecode_image_program(numeric_decoded);
    assert(numeric_roundtrip != NULL);
    assert(!numeric_roundtrip->constants[0].number_is_float);
    assert(numeric_roundtrip->constants[2].number_is_float);
    OutputBuffer numeric_arithmetic_output = {{{0}}, 0U};
    result = sok_vm_execute(runtime, numeric_roundtrip, capture,
                            &numeric_arithmetic_output);
    assert(result.code == SOK_VM_OK &&
           numeric_arithmetic_output.count == 10U);
    const double expected_numeric_values[] = {
        9.0, 7.5, 3.5, 2.0, 3.0, -3.0, 14.0, 5.0,
        9007199254740992.0, -7.0
    };
    for (size_t i = 0U; i < 10U; i++) {
        assert(sok_value_as_number(numeric_arithmetic_output.values[i],
                                   &number));
        if (number != expected_numeric_values[i]) {
            fprintf(stderr, "numeric arithmetic result %zu: got %.17g, expected %.17g\\n", i, number, expected_numeric_values[i]);
            assert(number == expected_numeric_values[i]);
        }
    }
    assert(sok_value_is_integer(numeric_arithmetic_output.values[0]));
    assert(!sok_value_is_integer(numeric_arithmetic_output.values[1]));
    assert(!sok_value_is_integer(numeric_arithmetic_output.values[2]));
    assert(sok_value_is_integer(numeric_arithmetic_output.values[3]));
    assert(sok_value_is_integer(numeric_arithmetic_output.values[4]));
    assert(sok_value_is_integer(numeric_arithmetic_output.values[5]));
    assert(sok_value_is_integer(numeric_arithmetic_output.values[6]));
    assert(!sok_value_is_integer(numeric_arithmetic_output.values[7]));
    assert(!sok_value_is_integer(numeric_arithmetic_output.values[8]));
    assert(sok_value_is_integer(numeric_arithmetic_output.values[9]));
    sok_bytecode_image_release(numeric_decoded);
    free(numeric_arithmetic_bytes);
    assert(sok_root_depth(runtime) == 0U);
    (void)sok_gc_collect(runtime);
    assert(sok_runtime_object_count(runtime) == 0U);

    /* The native nilai builtin returns every dictionary value. Native hash
     * iteration order is intentionally unspecified, matching konci's boundary. */
    const SokBytecodeConstant nilai_constants[] = {
        { .type = SOK_BC_STRING, .as.string = { "a", 1U } },
        { .type = SOK_BC_NUMBER, .as.number = 10.0 },
        { .type = SOK_BC_STRING, .as.string = { "b", 1U } },
        { .type = SOK_BC_NUMBER, .as.number = 20.0 },
        { .type = SOK_BC_STRING, .as.string = { "d", 1U } },
        { .type = SOK_BC_STRING, .as.string = { "nilai", 5U } }
    };
    const SokBytecodeInstruction nilai_code[] = {
        { SOK_BC_CONST, 0U, 0U }, { SOK_BC_CONST, 1U, 0U },
        { SOK_BC_CONST, 2U, 0U }, { SOK_BC_CONST, 3U, 0U },
        { SOK_BC_BUILD_DICT, 2U, 0U }, { SOK_BC_DEFINE, 4U, 1U },
        { SOK_BC_LOAD, 5U, 0U }, { SOK_BC_LOAD, 4U, 0U },
        { SOK_BC_CALL, 1U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation nilai_locations[11] = {{0}};
    const SokBytecodeProgram nilai_program = {
        SOK_BYTECODE_FORMAT_VERSION, nilai_constants, 6U,
        nilai_code, 11U, NULL, 0U, nilai_locations, 11U
    };
    OutputBuffer nilai_output = {{{0}}, 0U};
    result = sok_vm_execute(runtime, &nilai_program, capture, &nilai_output);
    assert(result.code == SOK_VM_OK && nilai_output.count == 1U);
    assert(sok_object_type(nilai_output.values[0]) == SOK_OBJECT_LIST);
    assert(sok_list_length(runtime, nilai_output.values[0]) == 2U);
    SokValue first_value, second_value;
    assert(sok_list_get(runtime, nilai_output.values[0], 0U, &first_value));
    assert(sok_list_get(runtime, nilai_output.values[0], 1U, &second_value));
    double first_number, second_number;
    assert(sok_value_as_number(first_value, &first_number));
    assert(sok_value_as_number(second_value, &second_number));
    assert((first_number == 10.0 && second_number == 20.0) ||
           (first_number == 20.0 && second_number == 10.0));
    assert(sok_root_depth(runtime) == 0U);
    (void)sok_gc_collect(runtime);
    assert(sok_runtime_object_count(runtime) == 0U);

    const SokBytecodeConstant nilai_bad_constants[] = {
        { .type = SOK_BC_STRING, .as.string = { "nilai", 5U } },
        { .type = SOK_BC_NUMBER, .as.number = 7.0 }
    };
    const SokBytecodeInstruction nilai_bad_code[] = {
        { SOK_BC_LOAD, 0U, 0U }, { SOK_BC_CONST, 1U, 0U },
        { SOK_BC_CALL, 1U, 0U }, { SOK_BC_POP, 0U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation nilai_bad_locations[5] = {{0}};
    const SokBytecodeProgram nilai_bad_program = {
        SOK_BYTECODE_FORMAT_VERSION, nilai_bad_constants, 2U,
        nilai_bad_code, 5U, NULL, 0U, nilai_bad_locations, 5U
    };
    result = sok_vm_execute(runtime, &nilai_bad_program, NULL, NULL);
    assert(result.code == SOK_VM_TYPE_ERROR);
    assert(sok_root_depth(runtime) == 0U);
    (void)sok_gc_collect(runtime);
    assert(sok_runtime_object_count(runtime) == 0U);

    /* SOK-visible byte-buffer builtins: raw bytes, aliases, clone, and type. */
    const SokBytecodeConstant byte_builtin_constants[] = {
        { .type = SOK_BC_STRING, .as.string = { "jieun_byte", 10U } },
        { .type = SOK_BC_STRING, .as.string = { "tambah_byte", 11U } },
        { .type = SOK_BC_STRING, .as.string = { "baca_byte", 9U } },
        { .type = SOK_BC_STRING, .as.string = { "panjang", 7U } },
        { .type = SOK_BC_STRING, .as.string = { "salin_byte", 10U } },
        { .type = SOK_BC_STRING, .as.string = { "jinis", 5U } },
        { .type = SOK_BC_NUMBER, .number_is_float = false, .as.number = 0.0 },
        { .type = SOK_BC_NUMBER, .number_is_float = false, .as.number = 1.0 },
        { .type = SOK_BC_NUMBER, .number_is_float = false, .as.number = 127.0 },
        { .type = SOK_BC_NUMBER, .number_is_float = false, .as.number = 128.0 },
        { .type = SOK_BC_NUMBER, .number_is_float = false, .as.number = 254.0 },
        { .type = SOK_BC_NUMBER, .number_is_float = false, .as.number = 255.0 },
        { .type = SOK_BC_NUMBER, .number_is_float = false, .as.number = 5.0 },
        { .type = SOK_BC_NUMBER, .number_is_float = false, .as.number = 6.0 },
        { .type = SOK_BC_NUMBER, .number_is_float = false, .as.number = 42.0 },
        { .type = SOK_BC_STRING, .as.string = { "buffer", 6U } },
        { .type = SOK_BC_STRING, .as.string = { "alias", 5U } },
        { .type = SOK_BC_STRING, .as.string = { "copy", 4U } },
        { .type = SOK_BC_NUMBER, .number_is_float = false, .as.number = 99.0 }
    };
    const SokBytecodeInstruction byte_builtin_code[] = {
        { SOK_BC_LOAD, 0U, 0U }, { SOK_BC_CALL, 0U, 0U },
        { SOK_BC_DEFINE, 15U, 0U },
        { SOK_BC_LOAD, 1U, 0U }, { SOK_BC_LOAD, 15U, 0U },
        { SOK_BC_CONST, 6U, 0U }, { SOK_BC_CALL, 2U, 0U }, { SOK_BC_POP, 0U, 0U },
        { SOK_BC_LOAD, 1U, 0U }, { SOK_BC_LOAD, 15U, 0U },
        { SOK_BC_CONST, 7U, 0U }, { SOK_BC_CALL, 2U, 0U }, { SOK_BC_POP, 0U, 0U },
        { SOK_BC_LOAD, 1U, 0U }, { SOK_BC_LOAD, 15U, 0U },
        { SOK_BC_CONST, 8U, 0U }, { SOK_BC_CALL, 2U, 0U }, { SOK_BC_POP, 0U, 0U },
        { SOK_BC_LOAD, 1U, 0U }, { SOK_BC_LOAD, 15U, 0U },
        { SOK_BC_CONST, 9U, 0U }, { SOK_BC_CALL, 2U, 0U }, { SOK_BC_POP, 0U, 0U },
        { SOK_BC_LOAD, 1U, 0U }, { SOK_BC_LOAD, 15U, 0U },
        { SOK_BC_CONST, 10U, 0U }, { SOK_BC_CALL, 2U, 0U }, { SOK_BC_POP, 0U, 0U },
        { SOK_BC_LOAD, 1U, 0U }, { SOK_BC_LOAD, 15U, 0U },
        { SOK_BC_CONST, 11U, 0U }, { SOK_BC_CALL, 2U, 0U }, { SOK_BC_POP, 0U, 0U },
        { SOK_BC_LOAD, 3U, 0U }, { SOK_BC_LOAD, 15U, 0U },
        { SOK_BC_CALL, 1U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_LOAD, 2U, 0U }, { SOK_BC_LOAD, 15U, 0U },
        { SOK_BC_CONST, 12U, 0U }, { SOK_BC_CALL, 2U, 0U },
        { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_LOAD, 15U, 0U }, { SOK_BC_DEFINE, 16U, 0U },
        { SOK_BC_LOAD, 1U, 0U }, { SOK_BC_LOAD, 16U, 0U },
        { SOK_BC_CONST, 14U, 0U }, { SOK_BC_CALL, 2U, 0U }, { SOK_BC_POP, 0U, 0U },
        { SOK_BC_LOAD, 2U, 0U }, { SOK_BC_LOAD, 15U, 0U },
        { SOK_BC_CONST, 13U, 0U }, { SOK_BC_CALL, 2U, 0U },
        { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_LOAD, 4U, 0U }, { SOK_BC_LOAD, 15U, 0U },
        { SOK_BC_CALL, 1U, 0U }, { SOK_BC_DEFINE, 17U, 0U },
        { SOK_BC_LOAD, 1U, 0U }, { SOK_BC_LOAD, 15U, 0U },
        { SOK_BC_CONST, 18U, 0U }, { SOK_BC_CALL, 2U, 0U }, { SOK_BC_POP, 0U, 0U },
        { SOK_BC_LOAD, 3U, 0U }, { SOK_BC_LOAD, 17U, 0U },
        { SOK_BC_CALL, 1U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_LOAD, 3U, 0U }, { SOK_BC_LOAD, 15U, 0U },
        { SOK_BC_CALL, 1U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_LOAD, 5U, 0U }, { SOK_BC_LOAD, 15U, 0U },
        { SOK_BC_CALL, 1U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation byte_builtin_locations[
        sizeof(byte_builtin_code) / sizeof(byte_builtin_code[0])] = {{0}};
    const SokBytecodeProgram byte_builtin_program = {
        SOK_BYTECODE_FORMAT_VERSION, byte_builtin_constants,
        sizeof(byte_builtin_constants) / sizeof(byte_builtin_constants[0]),
        byte_builtin_code,
        sizeof(byte_builtin_code) / sizeof(byte_builtin_code[0]),
        NULL, 0U, byte_builtin_locations,
        sizeof(byte_builtin_locations) / sizeof(byte_builtin_locations[0])
    };
    OutputBuffer byte_builtin_output = {{{0}}, 0U};
    result = sok_vm_execute(runtime, &byte_builtin_program, capture,
                            &byte_builtin_output);
    assert(result.code == SOK_VM_OK && byte_builtin_output.count == 6U);
    const double byte_builtin_expected[] = {6.0, 255.0, 42.0, 7.0, 8.0};
    for (size_t i = 0U; i < 5U; i++) {
        assert(sok_value_as_number(byte_builtin_output.values[i], &number));
        assert(number == byte_builtin_expected[i]);
        assert(sok_value_is_integer(byte_builtin_output.values[i]));
    }
    assert(sok_value_as_string(byte_builtin_output.values[5], &bytes, &length));
    assert(length == 4U && memcmp(bytes, "byte", 4U) == 0);
    assert(sok_root_depth(runtime) == 0U);
    (void)sok_gc_collect(runtime);
    assert(sok_runtime_object_count(runtime) == 0U);

    /* Byte builtin argument failures are deterministic VM errors. */
    const SokBytecodeConstant byte_fraction_constants[] = {
        { .type = SOK_BC_STRING, .as.string = { "jieun_byte", 10U } },
        { .type = SOK_BC_STRING, .as.string = { "tambah_byte", 11U } },
        { .type = SOK_BC_NUMBER, .number_is_float = true, .as.number = 1.5 },
        { .type = SOK_BC_STRING, .as.string = { "buffer", 6U } }
    };
    const SokBytecodeInstruction byte_fraction_code[] = {
        { SOK_BC_LOAD, 0U, 0U }, { SOK_BC_CALL, 0U, 0U },
        { SOK_BC_DEFINE, 3U, 0U }, { SOK_BC_LOAD, 1U, 0U },
        { SOK_BC_LOAD, 3U, 0U }, { SOK_BC_CONST, 2U, 0U },
        { SOK_BC_CALL, 2U, 0U }, { SOK_BC_POP, 0U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation byte_fraction_locations[9] = {{0}};
    const SokBytecodeProgram byte_fraction_program = {
        SOK_BYTECODE_FORMAT_VERSION, byte_fraction_constants, 4U,
        byte_fraction_code, 9U, NULL, 0U, byte_fraction_locations, 9U
    };
    result = sok_vm_execute(runtime, &byte_fraction_program, NULL, NULL);
    assert(result.code == SOK_VM_TYPE_ERROR);
    assert(result.instruction_offset == 6U);
    assert(sok_root_depth(runtime) == 0U);
    (void)sok_gc_collect(runtime);
    assert(sok_runtime_object_count(runtime) == 0U);


    /* File builtins are disabled by default and use only the supplied host capability. */
    const SokBytecodeConstant file_constants[] = {
        { .type = SOK_BC_STRING, .as.string = { "baca_file_byte", 14U } },
        { .type = SOK_BC_STRING, .as.string = { "input.bin", 9U } },
        { .type = SOK_BC_STRING, .as.string = { "tulis_file_byte", 15U } },
        { .type = SOK_BC_STRING, .as.string = { "output.bin", 10U } },
        { .type = SOK_BC_STRING, .as.string = { "buffer", 6U } }
    };
    const SokBytecodeInstruction file_code[] = {
        { SOK_BC_LOAD, 0U, 0U }, { SOK_BC_CONST, 1U, 0U },
        { SOK_BC_CALL, 1U, 0U }, { SOK_BC_DEFINE, 4U, 0U },
        { SOK_BC_LOAD, 2U, 0U }, { SOK_BC_CONST, 3U, 0U },
        { SOK_BC_LOAD, 4U, 0U }, { SOK_BC_CALL, 2U, 0U },
        { SOK_BC_POP, 0U, 0U }, { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation file_locations[10] = {{0}};
    const SokBytecodeProgram file_program = {
        SOK_BYTECODE_FORMAT_VERSION, file_constants, 5U,
        file_code, 10U, NULL, 0U, file_locations, 10U
    };
    result = sok_vm_execute(runtime, &file_program, NULL, NULL);
    assert(result.code == SOK_VM_FILE_ACCESS_UNAVAILABLE);
    assert(result.instruction_offset == 2U);
    assert(sok_root_depth(runtime) == 0U);
    (void)sok_gc_collect(runtime);
    assert(sok_runtime_object_count(runtime) == 0U);

    FileCapabilityProbe file_probe = {0U, 0U};
    const SokVMFileCapability file_capability = {
        test_file_read, test_file_write, &file_probe
    };
    result = sok_vm_execute_in_environment_with_capabilities(
        runtime, &file_program, sok_null(), NULL, NULL, NULL, NULL,
        &file_capability);
    assert(result.code == SOK_VM_OK);
    assert(file_probe.reads == 1U && file_probe.writes == 1U);
    assert(sok_root_depth(runtime) == 0U);
    (void)sok_gc_collect(runtime);
    assert(sok_runtime_object_count(runtime) == 0U);

    /* Binary64 bit primitives preserve exact IEEE-754 payloads through
       the SOK-visible byte-buffer API, without numeric conversion. */
    const uint64_t nan_payload = UINT64_C(0x7ff8000000001234);
    const uint64_t negative_zero_bits = UINT64_C(0x8000000000000000);
    double nan_value = 0.0;
    double negative_zero = 0.0;
    memcpy(&nan_value, &nan_payload, sizeof(nan_value));
    memcpy(&negative_zero, &negative_zero_bits, sizeof(negative_zero));
    const SokBytecodeConstant f64_constants[] = {
        { .type = SOK_BC_STRING, .as.string = { "jieun_byte", 10U } },
        { .type = SOK_BC_STRING, .as.string = { "tambah_f64_byte", 15U } },
        { .type = SOK_BC_NUMBER, .number_is_float = true, .as.number = nan_value },
        { .type = SOK_BC_NUMBER, .number_is_float = true, .as.number = negative_zero },
        { .type = SOK_BC_STRING, .as.string = { "buffer", 6U } },
        { .type = SOK_BC_STRING, .as.string = { "baca_f64_byte", 13U } },
        { .type = SOK_BC_NUMBER, .number_is_float = false, .as.number = 0.0 },
        { .type = SOK_BC_NUMBER, .number_is_float = false, .as.number = 8.0 }
    };
    const SokBytecodeInstruction f64_code[] = {
        { SOK_BC_LOAD, 0U, 0U }, { SOK_BC_CALL, 0U, 0U },
        { SOK_BC_DEFINE, 4U, 0U },
        { SOK_BC_LOAD, 1U, 0U }, { SOK_BC_LOAD, 4U, 0U },
        { SOK_BC_CONST, 2U, 0U }, { SOK_BC_CALL, 2U, 0U },
        { SOK_BC_POP, 0U, 0U },
        { SOK_BC_LOAD, 1U, 0U }, { SOK_BC_LOAD, 4U, 0U },
        { SOK_BC_CONST, 3U, 0U }, { SOK_BC_CALL, 2U, 0U },
        { SOK_BC_POP, 0U, 0U },
        { SOK_BC_LOAD, 5U, 0U }, { SOK_BC_LOAD, 4U, 0U },
        { SOK_BC_CONST, 6U, 0U }, { SOK_BC_CALL, 2U, 0U },
        { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_LOAD, 5U, 0U }, { SOK_BC_LOAD, 4U, 0U },
        { SOK_BC_CONST, 7U, 0U }, { SOK_BC_CALL, 2U, 0U },
        { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation f64_locations[
        sizeof(f64_code) / sizeof(f64_code[0])] = {{0}};
    const SokBytecodeProgram f64_program = {
        SOK_BYTECODE_FORMAT_VERSION, f64_constants,
        sizeof(f64_constants) / sizeof(f64_constants[0]),
        f64_code, sizeof(f64_code) / sizeof(f64_code[0]),
        NULL, 0U, f64_locations,
        sizeof(f64_locations) / sizeof(f64_locations[0])
    };
    OutputBuffer f64_output = {{{0}}, 0U};
    result = sok_vm_execute(runtime, &f64_program, capture, &f64_output);
    assert(result.code == SOK_VM_OK && f64_output.count == 2U);
    uint64_t observed_bits = 0U;
    assert(sok_value_as_number(f64_output.values[0], &number));
    memcpy(&observed_bits, &number, sizeof(observed_bits));
    assert(observed_bits == nan_payload);
    assert(sok_value_as_number(f64_output.values[1], &number));
    memcpy(&observed_bits, &number, sizeof(observed_bits));
    assert(observed_bits == negative_zero_bits);
    assert(sok_root_depth(runtime) == 0U);
    (void)sok_gc_collect(runtime);
    assert(sok_runtime_object_count(runtime) == 0U);

    /* An integer-tagged non-finite offset is malformed input. Reject it
       before any floating-point-to-size_t conversion (which would be UB). */
    const SokBytecodeConstant bad_offset_constants[] = {
        { .type = SOK_BC_STRING, .as.string = { "jieun_byte", 10U } },
        { .type = SOK_BC_STRING, .as.string = { "baca_f64_byte", 13U } },
        { .type = SOK_BC_NUMBER, .number_is_float = false, .as.number = nan_value },
        { .type = SOK_BC_STRING, .as.string = { "buffer", 6U } }
    };
    const SokBytecodeInstruction bad_offset_code[] = {
        { SOK_BC_LOAD, 0U, 0U }, { SOK_BC_CALL, 0U, 0U },
        { SOK_BC_DEFINE, 3U, 0U },
        { SOK_BC_LOAD, 1U, 0U }, { SOK_BC_LOAD, 3U, 0U },
        { SOK_BC_CONST, 2U, 0U }, { SOK_BC_CALL, 2U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation bad_offset_locations[
        sizeof(bad_offset_code) / sizeof(bad_offset_code[0])] = {{0}};
    const SokBytecodeProgram bad_offset_program = {
        SOK_BYTECODE_FORMAT_VERSION, bad_offset_constants,
        sizeof(bad_offset_constants) / sizeof(bad_offset_constants[0]),
        bad_offset_code, sizeof(bad_offset_code) / sizeof(bad_offset_code[0]),
        NULL, 0U, bad_offset_locations,
        sizeof(bad_offset_locations) / sizeof(bad_offset_locations[0])
    };
    result = sok_vm_execute(runtime, &bad_offset_program, NULL, NULL);
    /* The bytecode verifier rejects non-finite integer-tagged constants
       before execution; the builtin also keeps its own defensive guard. */
    assert(result.code == SOK_VM_INVALID_BYTECODE);
    assert(sok_root_depth(runtime) == 0U);
    (void)sok_gc_collect(runtime);
    assert(sok_runtime_object_count(runtime) == 0U);

    /*
     * VM-S2 runtime error taxonomy: these programs are valid SOKBC v2, so
     * failures must be reported by native dispatch (not bytecode validation).
     */
    const SokBytecodeConstant runtime_error_constants[] = {
        { .type = SOK_BC_STRING, .as.string = { "missing", 7U } },
        { .type = SOK_BC_STRING, .as.string = { "x", 1U } },
        { .type = SOK_BC_STRING, .as.string = { "+", 1U } },
        { .type = SOK_BC_STRING, .as.string = { "%", 1U } },
        { .type = SOK_BC_NUMBER, .as.number = 1.0 },
        { .type = SOK_BC_NUMBER, .as.number = 2.0 },
        { .type = SOK_BC_NUMBER, .as.number = 0.0 }
    };

    const SokBytecodeInstruction missing_name_code[] = {
        { SOK_BC_LOAD, 0U, 0U }, { SOK_BC_POP, 0U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation missing_name_locations[3] = {{0}};
    const SokBytecodeProgram missing_name_program = {
        SOK_BYTECODE_FORMAT_VERSION, runtime_error_constants, 7U,
        missing_name_code, 3U, NULL, 0U, missing_name_locations, 3U
    };
    result = sok_vm_execute(runtime, &missing_name_program, NULL, NULL);
    assert(result.code == SOK_VM_NAME_ERROR);
    assert(result.instruction_offset == 0U);
    assert(result.validation_code == SOK_BC_VALID);

    const SokBytecodeInstruction duplicate_binding_code[] = {
        { SOK_BC_CONST, 4U, 0U }, { SOK_BC_DEFINE, 1U, 1U },
        { SOK_BC_CONST, 5U, 0U }, { SOK_BC_DEFINE, 1U, 1U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation duplicate_binding_locations[5] = {{0}};
    const SokBytecodeProgram duplicate_binding_program = {
        SOK_BYTECODE_FORMAT_VERSION, runtime_error_constants, 7U,
        duplicate_binding_code, 5U, NULL, 0U,
        duplicate_binding_locations, 5U
    };
    result = sok_vm_execute(runtime, &duplicate_binding_program, NULL, NULL);
    assert(result.code == SOK_VM_DUPLICATE_BINDING);
    assert(result.instruction_offset == 3U);
    assert(result.validation_code == SOK_BC_VALID);

    const SokBytecodeInstruction immutable_assignment_code[] = {
        { SOK_BC_CONST, 4U, 0U }, { SOK_BC_DEFINE, 1U, 0U },
        { SOK_BC_CONST, 5U, 0U }, { SOK_BC_STORE, 1U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation immutable_assignment_locations[5] = {{0}};
    const SokBytecodeProgram immutable_assignment_program = {
        SOK_BYTECODE_FORMAT_VERSION, runtime_error_constants, 7U,
        immutable_assignment_code, 5U, NULL, 0U,
        immutable_assignment_locations, 5U
    };
    result = sok_vm_execute(runtime, &immutable_assignment_program, NULL, NULL);
    assert(result.code == SOK_VM_IMMUTABLE_ASSIGNMENT);
    assert(result.instruction_offset == 3U);
    assert(result.validation_code == SOK_BC_VALID);

    const SokBytecodeInstruction scope_underflow_code[] = {
        { SOK_BC_EXIT_SCOPE, 0U, 0U }, { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation scope_underflow_locations[2] = {{0}};
    const SokBytecodeProgram scope_underflow_program = {
        SOK_BYTECODE_FORMAT_VERSION, runtime_error_constants, 7U,
        scope_underflow_code, 2U, NULL, 0U,
        scope_underflow_locations, 2U
    };
    result = sok_vm_execute(runtime, &scope_underflow_program, NULL, NULL);
    assert(result.code == SOK_VM_SCOPE_ERROR);
    assert(result.instruction_offset == 0U);
    assert(result.validation_code == SOK_BC_VALID);

    const SokBytecodeInstruction binary_type_error_code[] = {
        { SOK_BC_CONST, 4U, 0U }, { SOK_BC_CONST, 0U, 0U },
        { SOK_BC_BINARY, 2U, 0U }, { SOK_BC_POP, 0U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation binary_type_error_locations[5] = {{0}};
    const SokBytecodeProgram binary_type_error_program = {
        SOK_BYTECODE_FORMAT_VERSION, runtime_error_constants, 7U,
        binary_type_error_code, 5U, NULL, 0U,
        binary_type_error_locations, 5U
    };
    result = sok_vm_execute(runtime, &binary_type_error_program, NULL, NULL);
    assert(result.code == SOK_VM_TYPE_ERROR);
    assert(result.instruction_offset == 2U);
    assert(result.validation_code == SOK_BC_VALID);

    const SokBytecodeInstruction modulo_zero_code[] = {
        { SOK_BC_CONST, 4U, 0U }, { SOK_BC_CONST, 6U, 0U },
        { SOK_BC_BINARY, 3U, 0U }, { SOK_BC_POP, 0U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation modulo_zero_locations[5] = {{0}};
    const SokBytecodeProgram modulo_zero_program = {
        SOK_BYTECODE_FORMAT_VERSION, runtime_error_constants, 7U,
        modulo_zero_code, 5U, NULL, 0U,
        modulo_zero_locations, 5U
    };
    result = sok_vm_execute(runtime, &modulo_zero_program, NULL, NULL);
    assert(result.code == SOK_VM_ARITHMETIC_ERROR);
    assert(result.instruction_offset == 2U);
    assert(result.validation_code == SOK_BC_VALID);

    sok_runtime_destroy(runtime);
    return 0;
}
