#include "sok_compiler.h"
#include "sok_lexer.h"
#include "sok_vm.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *read_file(const char *path, size_t *length) {
    FILE *file = fopen(path, "rb");
    assert(file != NULL);
    assert(fseek(file, 0, SEEK_END) == 0);
    long size = ftell(file);
    assert(size >= 0);
    assert(fseek(file, 0, SEEK_SET) == 0);
    char *bytes = (char *)malloc((size_t)size + 1U);
    assert(bytes != NULL);
    assert(fread(bytes, 1U, (size_t)size, file) == (size_t)size);
    assert(fclose(file) == 0);
    bytes[(size_t)size] = '\0';
    *length = (size_t)size;
    return bytes;
}

static SokNativeProgram *compile_source(const char *source, size_t length) {
    SokTokenArray tokens = {0};
    SokLexResult lexed = sok_lex(source, length, &tokens);
    assert(lexed.code == SOK_LEX_OK);
    SokAstNode *ast = NULL;
    SokParseResult parsed = sok_parse(&tokens, &ast);
    assert(parsed.code == SOK_PARSE_OK && ast != NULL);
    SokNativeProgram *program = NULL;
    SokCompileResult compiled = sok_compile_native(ast, &program);
    assert(compiled.code == SOK_COMPILE_OK && program != NULL);
    sok_ast_destroy(ast);
    sok_token_array_destroy(&tokens);
    return program;
}

static SokValue string_value(SokRuntime *runtime, const char *text) {
    SokValue value = sok_string(runtime, text, strlen(text));
    assert(sok_value_type(value) == SOK_VALUE_OBJECT);
    return value;
}

static void dictionary_set(SokRuntime *runtime, SokValue dictionary,
                           const char *name, SokValue value) {
    SokValue key = string_value(runtime, name);
    assert(sok_dictionary_set(runtime, dictionary, key, value));
}

static SokValue instruction(SokRuntime *runtime, const char *opcode,
                            SokValue operand_a, SokValue operand_b) {
    SokValue record = sok_dictionary_new(runtime);
    assert(sok_value_type(record) == SOK_VALUE_OBJECT);
    dictionary_set(runtime, record, "op", string_value(runtime, opcode));
    dictionary_set(runtime, record, "a", operand_a);
    dictionary_set(runtime, record, "b", operand_b);
    return record;
}

static SokValue make_guest_program(SokRuntime *runtime, bool try_private_name) {
    SokValue descriptor = sok_dictionary_new(runtime);
    SokValue constants = sok_list_new(runtime);
    SokValue instructions = sok_list_new(runtime);
    SokValue prototypes = sok_list_new(runtime);
    assert(sok_value_type(descriptor) == SOK_VALUE_OBJECT);
    assert(sok_value_type(constants) == SOK_VALUE_OBJECT);
    assert(sok_value_type(instructions) == SOK_VALUE_OBJECT);
    assert(sok_value_type(prototypes) == SOK_VALUE_OBJECT);

    if (try_private_name) {
        assert(sok_list_append(runtime, constants, string_value(runtime, "run")));
        assert(sok_list_append(runtime, instructions, instruction(
            runtime, "LOAD", string_value(runtime, "run"), sok_integer(0.0))));
        assert(sok_list_append(runtime, instructions, instruction(
            runtime, "POP", sok_integer(0.0), sok_integer(0.0))));
    } else {
        assert(sok_list_append(runtime, constants,
            string_value(runtime, "native-host-wrapper-ok")));
        assert(sok_list_append(runtime, instructions, instruction(
            runtime, "CONST", sok_integer(0.0), sok_integer(0.0))));
        assert(sok_list_append(runtime, instructions, instruction(
            runtime, "PRINT", sok_integer(0.0), sok_integer(0.0))));
    }
    assert(sok_list_append(runtime, instructions, instruction(
        runtime, "HALT", sok_integer(0.0), sok_integer(0.0))));

    dictionary_set(runtime, descriptor, "version", sok_integer(1.0));
    dictionary_set(runtime, descriptor, "constants", constants);
    dictionary_set(runtime, descriptor, "instructions", instructions);
    dictionary_set(runtime, descriptor, "prototypes", prototypes);
    return descriptor;
}

static SokValue dictionary_get_name(SokRuntime *runtime, SokValue dictionary,
                                    const char *name) {
    SokValue key = string_value(runtime, name);
    SokValue value = sok_null();
    assert(sok_dictionary_get(runtime, dictionary, key, &value));
    return value;
}

static SokValue invoke_through_host_wrapper(SokRuntime *runtime,
                                             SokValue trusted_environment,
                                             SokValue guest_descriptor) {
    static const SokBytecodeConstant constants[] = {
        { .type = SOK_BC_STRING, .as.string = { "run", 3U } },
        { .type = SOK_BC_STRING, .as.string = { "__guest_program", 15U } },
        { .type = SOK_BC_STRING, .as.string = { "__host_result", 13U } }
    };
    static const SokBytecodeInstruction instructions[] = {
        { SOK_BC_LOAD, 0U, 0U },
        { SOK_BC_LOAD, 1U, 0U },
        { SOK_BC_CALL, 1U, 0U },
        { SOK_BC_DEFINE, 2U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation locations[
        sizeof(instructions) / sizeof(instructions[0])] = {{0}};
    const SokBytecodeProgram wrapper = {
        SOK_BYTECODE_FORMAT_VERSION,
        constants, sizeof(constants) / sizeof(constants[0]),
        instructions, sizeof(instructions) / sizeof(instructions[0]),
        NULL, 0U, locations,
        sizeof(locations) / sizeof(locations[0])
    };

    SokValue invocation_environment =
        sok_environment_new(runtime, trusted_environment);
    assert(sok_value_type(invocation_environment) == SOK_VALUE_OBJECT);
    assert(sok_root_push(runtime, invocation_environment));
    SokValue guest_name = string_value(runtime, "__guest_program");
    assert(sok_environment_define(runtime, invocation_environment,
                                  guest_name, guest_descriptor));
    SokVMResult executed = sok_vm_execute_in_environment(
        runtime, &wrapper, invocation_environment, NULL, NULL);
    if (executed.code != SOK_VM_OK) {
        fprintf(stderr, "host wrapper failed: code=%d offset=%zu validation=%d\\n",
                (int)executed.code, executed.instruction_offset,
                (int)executed.validation_code);
    }
    assert(executed.code == SOK_VM_OK);
    SokValue result_name = string_value(runtime, "__host_result");
    SokValue result = sok_null();
    assert(sok_environment_get(runtime, invocation_environment,
                               result_name, &result));
    assert(sok_root_pop(runtime, 1U));
    return result;
}

int main(int argc, char **argv) {
    assert(argc == 2);
    size_t source_length = 0U;
    char *source = read_file(argv[1], &source_length);
    SokNativeProgram *trusted_program = compile_source(source, source_length);
    free(source);

    SokRuntime *runtime = sok_runtime_new();
    assert(runtime != NULL);
    size_t root_base = sok_root_depth(runtime);
    SokValue trusted_environment = sok_environment_new(runtime, sok_null());
    assert(sok_value_type(trusted_environment) == SOK_VALUE_OBJECT);
    assert(sok_root_push(runtime, trusted_environment));

    const SokBytecodeProgram *trusted_bytecode =
        sok_native_program_bytecode(trusted_program);
    assert(trusted_bytecode != NULL);
    SokVMResult bootstrap = sok_vm_execute_in_environment(
        runtime, trusted_bytecode, trusted_environment, NULL, NULL);
    assert(bootstrap.code == SOK_VM_OK);

    SokValue success_descriptor = make_guest_program(runtime, false);
    assert(sok_root_push(runtime, success_descriptor));
    SokValue success = invoke_through_host_wrapper(
        runtime, trusted_environment, success_descriptor);
    assert(sok_value_as_bool(dictionary_get_name(runtime, success, "ok"),
                             &(bool){false}));
    bool ok = false;
    assert(sok_value_as_bool(dictionary_get_name(runtime, success, "ok"), &ok));
    assert(ok);
    SokValue output = dictionary_get_name(runtime, success, "output");
    assert(sok_object_type(output) == SOK_OBJECT_LIST);
    assert(sok_list_length(runtime, output) == 1U);
    SokValue printed = sok_null();
    assert(sok_list_get(runtime, output, 0U, &printed));
    const char *printed_bytes = NULL;
    size_t printed_length = 0U;
    assert(sok_value_as_string(printed, &printed_bytes, &printed_length));
    assert(printed_length == strlen("native-host-wrapper-ok"));
    assert(memcmp(printed_bytes, "native-host-wrapper-ok", printed_length) == 0);

    SokValue isolated_descriptor = make_guest_program(runtime, true);
    assert(sok_root_push(runtime, isolated_descriptor));
    SokValue isolated = invoke_through_host_wrapper(
        runtime, trusted_environment, isolated_descriptor);
    ok = true;
    assert(sok_value_as_bool(dictionary_get_name(runtime, isolated, "ok"), &ok));
    assert(!ok);
    SokValue error_code = dictionary_get_name(runtime, isolated, "error_code");
    const char *error_bytes = NULL;
    size_t error_length = 0U;
    assert(sok_value_as_string(error_code, &error_bytes, &error_length));
    assert(error_length == strlen("NAME_ERROR"));
    assert(memcmp(error_bytes, "NAME_ERROR", error_length) == 0);

    assert(sok_root_pop(runtime, 3U));
    assert(sok_root_depth(runtime) == root_base);
    (void)sok_gc_collect(runtime);
    assert(sok_runtime_object_count(runtime) == 0U);
    sok_runtime_destroy(runtime);
    sok_native_program_destroy(trusted_program);
    return 0;
}
