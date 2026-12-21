#include "sok_vm_loader.h"
#include <stdio.h>
#include <string.h>

static void print_value(SokRuntime *runtime, SokValue value, unsigned depth) {
    if (depth > 8U) { fputs("…", stdout); return; }
    if (value.type == SOK_VALUE_NULL) { fputs("kosong", stdout); return; }
    if (value.type == SOK_VALUE_BOOL) {
        bool b = false; (void)sok_value_as_bool(value, &b);
        fputs(b ? "leres" : "salah", stdout); return;
    }
    if (value.type == SOK_VALUE_NUMBER) {
        double n = 0.0; (void)sok_value_as_number(value, &n);
        printf("%.15g", n); return;
    }
    if (value.type == SOK_VALUE_OBJECT) {
        SokObjectType type = sok_object_type(value);
        if (type == SOK_OBJECT_STRING) {
            const char *bytes = NULL; size_t length = 0U;
            if (sok_value_as_string(value, &bytes, &length) && length)
                fwrite(bytes, 1U, length, stdout);
            return;
        }
        if (type == SOK_OBJECT_LIST) {
            size_t count = sok_list_length(runtime, value); fputc('[', stdout);
            for (size_t i = 0U; i < count; i++) {
                SokValue item; if (i) fputs(", ", stdout);
                if (sok_list_get(runtime, value, i, &item))
                    print_value(runtime, item, depth + 1U);
            }
            fputc(']', stdout); return;
        }
        if (type == SOK_OBJECT_DICTIONARY) { fputs("{kamus}", stdout); return; }
    }
    fputs("<nilai>", stdout);
}
static void output_value(void *context, SokValue value) {
    print_value((SokRuntime *)context, value, 0U);
    fputc('\n', stdout);
}
int main(int argc, char **argv) {
    if (argc == 2 && strcmp(argv[1], "--help") == 0) {
        puts("usage: sok-vm [--stdlib <directory>] <program.sokbc>");
        puts("Executes precompiled SOKBC files and imports only precompiled .sokbc modules.");
        return 0;
    }
    if (argc == 2)
        return sok_vm_run_bytecode_file(argv[1], NULL, output_value, NULL);
    if (argc == 4 && strcmp(argv[1], "--stdlib") == 0)
        return sok_vm_run_bytecode_file(argv[3], argv[2], output_value, NULL);
    fprintf(stderr, "usage: sok-vm [--stdlib <directory>] <program.sokbc>\n");
    return 64;
}
