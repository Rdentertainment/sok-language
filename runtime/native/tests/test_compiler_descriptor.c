#include "sok_compiler_descriptor.h"
#include <stdio.h>
#include <string.h>

static bool set_field(SokRuntime *runtime, SokValue dictionary,
                      const char *name, SokValue value) {
    SokValue key = sok_string(runtime, name, strlen(name));
    return sok_value_type(key) == SOK_VALUE_OBJECT &&
           sok_dictionary_set(runtime, dictionary, key, value);
}

static SokValue make_descriptor(SokRuntime *runtime, bool valid) {
    SokValue descriptor = sok_dictionary_new(runtime);
    SokValue constants = sok_list_new(runtime);
    SokValue instructions = sok_list_new(runtime);
    SokValue prototypes = sok_list_new(runtime);
    SokValue source_map = sok_list_new(runtime);
    if (!set_field(runtime, descriptor, "ok", sok_bool(true)) ||
        !set_field(runtime, descriptor, "version", sok_number(2.0)) ||
        !set_field(runtime, descriptor, "constants", constants) ||
        !set_field(runtime, descriptor, "instructions", instructions) ||
        !set_field(runtime, descriptor, "prototypes", prototypes) ||
        !set_field(runtime, descriptor, "source_map", source_map)) return sok_null();
    if (!valid) {
        SokValue bad = sok_dictionary_new(runtime);
        if (!set_field(runtime, bad, "type", sok_number(999.0)) ||
            !set_field(runtime, bad, "value", sok_null()) ||
            !sok_list_append(runtime, constants, bad)) return sok_null();
    }
    return descriptor;
}

int main(void) {
    SokRuntime *runtime = sok_runtime_new();
    if (runtime == NULL) return 1;
    SokValue valid = make_descriptor(runtime, true);
    if (sok_value_type(valid) != SOK_VALUE_OBJECT || !sok_root_push(runtime, valid)) {
        sok_runtime_destroy(runtime);
        return 1;
    }
    SokBytecodeProgram program;
    if (!sok_compiler_descriptor_to_bytecode(runtime, valid, &program) ||
        program.version != 2U || program.constant_count != 0U ||
        program.instruction_count != 0U || program.prototype_count != 0U ||
        program.source_map_count != 0U) {
        fprintf(stderr, "valid descriptor conversion failed\\n");
        sok_compiler_descriptor_destroy(&program);
        sok_runtime_destroy(runtime);
        return 1;
    }
    sok_compiler_descriptor_destroy(&program);

    SokValue invalid = make_descriptor(runtime, false);
    if (sok_value_type(invalid) != SOK_VALUE_OBJECT || !sok_root_push(runtime, invalid)) {
        sok_runtime_destroy(runtime);
        return 1;
    }
    if (sok_compiler_descriptor_to_bytecode(runtime, invalid, &program)) {
        fprintf(stderr, "invalid descriptor unexpectedly converted\\n");
        sok_compiler_descriptor_destroy(&program);
        sok_runtime_destroy(runtime);
        return 1;
    }
    puts("compiler descriptor conversion tests passed");
    sok_runtime_destroy(runtime);
    return 0;
}
