#include "sok_vm_loader.h"
#include <stdio.h>
#include <string.h>

static unsigned output_count;

static bool prepare_environment(SokRuntime *runtime, SokValue environment,
                                void *context) {
    (void)context;
    SokValue name = sok_string(runtime, "injected_value", 14U);
    if (sok_value_type(name) != SOK_VALUE_OBJECT ||
        !sok_root_push(runtime, name)) return false;
    SokValue value = sok_string(runtime, "binding-ready", 13U);
    if (sok_value_type(value) != SOK_VALUE_OBJECT ||
        !sok_root_push(runtime, value)) {
        (void)sok_root_pop(runtime, 1U);
        return false;
    }
    bool ok = sok_environment_define(runtime, environment, name, value);
    (void)sok_root_pop(runtime, 2U);
    return ok;
}

static void capture_output(void *context, SokValue value) {
    (void)context;
    const char *bytes = NULL;
    size_t length = 0U;
    if (sok_value_as_string(value, &bytes, &length) &&
        length == 13U && memcmp(bytes, "binding-ready", 13U) == 0)
        output_count++;
}

int main(int argc, char **argv) {
    if (argc != 2) return 64;
    int status = sok_vm_run_bytecode_file_with_environment(
        argv[1], NULL, capture_output, prepare_environment, NULL);
    if (status != 0 || output_count != 1U) {
        fprintf(stderr, "VM environment binding test failed (status=%d, output=%u)\n",
                status, output_count);
        return 1;
    }
    puts("VM root environment binding test passed");
    return 0;
}
