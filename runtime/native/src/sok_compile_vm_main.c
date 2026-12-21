#define _POSIX_C_SOURCE 200809L
#include "sok_compiler_descriptor.h"
#include "sok_vm_loader.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    SokVMSourceEnvironment source;
    const char *output_path;
} CompileContext;

static char *read_source(const char *path, size_t *length) {
    FILE *file = fopen(path, "rb");
    if (!file) return NULL;
    if (fseek(file, 0, SEEK_END) != 0) { fclose(file); return NULL; }
    long size = ftell(file);
    if (size < 0 || (unsigned long)size > SIZE_MAX ||
        fseek(file, 0, SEEK_SET) != 0) { fclose(file); return NULL; }
    char *bytes = malloc((size_t)size ? (size_t)size : 1U);
    if (!bytes) { fclose(file); return NULL; }
    size_t count = fread(bytes, 1U, (size_t)size, file);
    bool failed = count != (size_t)size || ferror(file);
    fclose(file);
    if (failed) { free(bytes); return NULL; }
    *length = count;
    return bytes;
}

static bool prepare_source(SokRuntime *runtime, SokValue environment,
                           void *context) {
    CompileContext *compile = context;
    return sok_vm_bind_source_environment(runtime, environment,
                                           &compile->source);
}

static bool write_output(const char *path, const uint8_t *bytes, size_t length) {
    size_t path_length = strlen(path);
    if (path_length > SIZE_MAX - 5U) return false;
    char *temporary = malloc(path_length + 5U);
    if (!temporary) return false;
    memcpy(temporary, path, path_length);
    memcpy(temporary + path_length, ".tmp", 5U);
    FILE *file = fopen(temporary, "wb");
    bool ok = file != NULL;
    if (ok && length && fwrite(bytes, 1U, length, file) != length) ok = false;
    if (file && fflush(file) != 0) ok = false;
    if (file && fclose(file) != 0) ok = false;
    if (ok && rename(temporary, path) != 0) ok = false;
    if (!ok) {
        fprintf(stderr, "sok-compile-vm: cannot write '%s': %s\n",
                path, strerror(errno));
        (void)remove(temporary);
    }
    free(temporary);
    return ok;
}

static bool finish_compile(SokRuntime *runtime, SokValue environment,
                           void *context) {
    CompileContext *compile = context;
    SokValue name = sok_string(runtime, "native_code", 11U);
    SokValue descriptor;
    if (sok_value_type(name) != SOK_VALUE_OBJECT ||
        !sok_environment_get(runtime, environment, name, &descriptor)) {
        fputs("sok-compile-vm: compiler driver did not define native_code\n", stderr);
        return false;
    }
    SokBytecodeProgram program;
    if (!sok_compiler_descriptor_to_bytecode(runtime, descriptor, &program)) {
        fputs("sok-compile-vm: compiler returned an invalid bytecode descriptor\n", stderr);
        return false;
    }
    uint8_t *bytes = NULL;
    size_t length = 0U;
    SokBytecodeCodecResult encoded = sok_bytecode_encode(&program, &bytes, &length);
    sok_compiler_descriptor_destroy(&program);
    if (encoded.code != SOK_BC_CODEC_OK) {
        fprintf(stderr, "sok-compile-vm: bytecode encoding failed (code %d, offset %zu)\n",
                (int)encoded.code, encoded.offset);
        free(bytes);
        return false;
    }
    bool ok = write_output(compile->output_path, bytes, length);
    free(bytes);
    if (ok) printf("compiled %s -> %s (%zu bytes)\n",
                   "(source)", compile->output_path, length);
    return ok;
}

int main(int argc, char **argv) {
    const char *stdlib = NULL;
    int index = 1;
    if (argc > 1 && strcmp(argv[1], "--help") == 0) {
        puts("usage: sok-compile-vm [--stdlib <directory>] <compiler-driver.sokbc> <source.sok> <output.sokbc>");
        puts("Runs the SOK-written compiler driver in the bytecode-only VM.");
        return 0;
    }
    if (argc > 1 && strcmp(argv[1], "--stdlib") == 0) {
        if (argc < 6) {
            fputs("usage: sok-compile-vm [--stdlib <directory>] <compiler-driver.sokbc> <source.sok> <output.sokbc>\n", stderr);
            return 64;
        }
        stdlib = argv[2];
        index = 3;
    }
    if (argc - index != 3) {
        fputs("usage: sok-compile-vm [--stdlib <directory>] <compiler-driver.sokbc> <source.sok> <output.sokbc>\n", stderr);
        return 64;
    }
    size_t source_length = 0U;
    char *source = read_source(argv[index + 1], &source_length);
    if (!source) {
        fprintf(stderr, "sok-compile-vm: cannot read source '%s': %s\n",
                argv[index + 1], strerror(errno));
        return 66;
    }
    CompileContext context = {{source, source_length}, argv[index + 2]};
    int status = sok_vm_run_bytecode_file_with_callbacks(
        argv[index], stdlib, NULL, prepare_source, &context,
        finish_compile, &context);
    free(source);
    return status;
}
