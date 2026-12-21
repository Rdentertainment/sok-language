#include "sok_vm_loader.h"
#include <stdio.h>
#include <string.h>

static const char source_text[] = "line one\r\nline two";
static unsigned output_count;

static bool prepare_environment(SokRuntime *runtime, SokValue environment,
                                void *context) {
    SokVMSourceEnvironment source = {
        source_text, sizeof(source_text) - 1U
    };
    (void)context;
    if (!sok_vm_bind_source_environment(runtime, environment, &source))
        return false;

    size_t root_base = sok_root_depth(runtime);
    SokValue name = sok_string(runtime, "source_lines", 12U);
    if (sok_value_type(name) != SOK_VALUE_OBJECT || !sok_root_push(runtime, name))
        goto failed;
    SokValue lines;
    if (!sok_environment_get(runtime, environment, name, &lines) ||
        sok_object_type(lines) != SOK_OBJECT_LIST ||
        sok_list_length(runtime, lines) != 2U) goto failed;
    SokValue first, second;
    const char *bytes = NULL;
    size_t length = 0U;
    if (!sok_list_get(runtime, lines, 0U, &first) ||
        !sok_value_as_string(first, &bytes, &length) ||
        length != 8U || memcmp(bytes, "line one", 8U) != 0 ||
        !sok_list_get(runtime, lines, 1U, &second) ||
        !sok_value_as_string(second, &bytes, &length) ||
        length != 8U || memcmp(bytes, "line two", 8U) != 0) goto failed;
    (void)sok_root_pop(runtime, sok_root_depth(runtime) - root_base);
    return true;

failed:
    (void)sok_root_pop(runtime, sok_root_depth(runtime) - root_base);
    return false;
}

static void capture_output(void *context, SokValue value) {
    (void)context;
    const char *bytes = NULL;
    size_t length = 0U;
    if (sok_value_as_string(value, &bytes, &length) &&
        length == sizeof(source_text) - 1U &&
        memcmp(bytes, source_text, length) == 0)
        output_count++;
}

int main(int argc, char **argv) {
    if (argc != 2) return 64;
    int status = sok_vm_run_bytecode_file_with_environment(
        argv[1], NULL, capture_output, prepare_environment, NULL);
    if (status != 0 || output_count != 1U) {
        fprintf(stderr, "VM source environment test failed (status=%d, output=%u)\\n",
                status, output_count);
        return 1;
    }
    puts("VM source environment binding test passed");
    return 0;
}
