#define _XOPEN_SOURCE 700
#include "sok_bytecode.h"
#include "sok_vm.h"
#include <stdio.h>
#include <stdlib.h>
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
static char *read_file(const char *path, size_t *length) {
    FILE *file = fopen(path, "rb");
    if (!file) return NULL;
    if (fseek(file, 0, SEEK_END) != 0) { fclose(file); return NULL; }
    long size = ftell(file);
    if (size < 0 || (unsigned long)size > SIZE_MAX ||
        fseek(file, 0, SEEK_SET) != 0) { fclose(file); return NULL; }
    char *bytes = malloc((size_t)size ? (size_t)size : 1U);
    if (!bytes) { fclose(file); return NULL; }
    size_t read_count = fread(bytes, 1U, (size_t)size, file);
    bool failed = read_count != (size_t)size || ferror(file);
    fclose(file);
    if (failed) { free(bytes); return NULL; }
    *length = read_count;
    return bytes;
}
int main(int argc, char **argv) {
    if (argc != 2 || strcmp(argv[1], "--help") == 0) {
        fprintf(argc == 2 ? stdout : stderr,
                "usage: sok-vm <program.sokbc>\n"
                "Executes a precompiled SOKBC file without the source compiler.\n"
                "This initial runtime-only runner does not load imported modules.\n");
        return argc == 2 ? 0 : 64;
    }
    size_t length = 0U;
    char *bytes = read_file(argv[1], &length);
    if (!bytes) {
        fprintf(stderr, "sok-vm: cannot read '%s'\n", argv[1]);
        return 66;
    }
    SokBytecodeCodecResult decoded = {SOK_BC_CODEC_INVALID_ARGUMENT, 0U};
    SokBytecodeImage *image = sok_bytecode_decode((const uint8_t *)bytes, length, &decoded);
    free(bytes);
    if (!image) {
        fprintf(stderr, "sok-vm: invalid SOKBC at byte %zu (codec error %d)\n",
                decoded.offset, (int)decoded.code);
        return 65;
    }
    SokRuntime *runtime = sok_runtime_new();
    if (!runtime) {
        fputs("sok-vm: cannot initialize runtime\n", stderr);
        sok_bytecode_image_release(image);
        return 70;
    }
    SokVMResult result = sok_vm_execute(runtime, sok_bytecode_image_program(image),
                                        output_value, runtime);
    if (result.code != SOK_VM_OK) {
        fprintf(stderr, "sok-vm: runtime error at instruction %zu (code %d)\n",
                result.instruction_offset, (int)result.code);
    }
    sok_runtime_destroy(runtime);
    sok_bytecode_image_release(image);
    return result.code == SOK_VM_OK ? 0 : 70;
}
