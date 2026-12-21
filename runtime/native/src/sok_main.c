#define _XOPEN_SOURCE 700
#include "sok_compiler.h"
#include "sok_lexer.h"
#include "sok_vm.h"
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

typedef struct { char *path; SokValue environment; } ModuleCacheEntry;
typedef struct {
    SokRuntime *runtime;
    char root_path[PATH_MAX];
    char stdlib_path[PATH_MAX];
    char current_source_path[PATH_MAX];
    SokValue global_environment;
    SokValue cache_roots;
    ModuleCacheEntry *cache;
    size_t cache_count, cache_capacity;
    char **loading;
    size_t loading_count, loading_capacity;
    char error[768];
} ModuleLoader;

static void print_value(SokRuntime *runtime, SokValue value, unsigned depth) {
    if (depth > 8U) { fputs("…", stdout); return; }
    if (value.type == SOK_VALUE_NULL) { fputs("kosong", stdout); return; }
    if (value.type == SOK_VALUE_BOOL) {
        bool b = false; (void)sok_value_as_bool(value, &b);
        fputs(b ? "leres" : "salah", stdout); return;
    }
    if (value.type == SOK_VALUE_NUMBER) {
        double n = 0; (void)sok_value_as_number(value, &n);
        printf("%.15g", n); return;
    }
    if (value.type == SOK_VALUE_OBJECT) {
        SokObjectType type = sok_object_type(value);
        if (type == SOK_OBJECT_STRING) {
            const char *bytes = NULL; size_t len = 0;
            if (sok_value_as_string(value, &bytes, &len) && len)
                fwrite(bytes, 1U, len, stdout);
            return;
        }
        if (type == SOK_OBJECT_LIST) {
            size_t count = sok_list_length(runtime, value); fputc('[', stdout);
            for (size_t i = 0; i < count; i++) {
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
    print_value((SokRuntime *)context, value, 0U); fputc('\n', stdout);
}
static char *read_source(const char *path, size_t *length) {
    FILE *f = fopen(path, "rb"); if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
    long size = ftell(f);
    if (size < 0 || (unsigned long)size > SIZE_MAX - 1U ||
        fseek(f, 0, SEEK_SET) != 0) { fclose(f); return NULL; }
    char *data = (char *)malloc((size_t)size + 1U);
    if (!data) { fclose(f); return NULL; }
    size_t got = fread(data, 1U, (size_t)size, f);
    if (got != (size_t)size || ferror(f)) {
        free(data); fclose(f); return NULL;
    }
    fclose(f); data[got] = '\0'; *length = got; return data;
}
static const char *vm_error(SokVMExecutionCode c) {
    static const char *names[] = {
        "ok", "invalid argument", "invalid bytecode", "out of memory",
        "stack limit", "stack underflow", "type error", "invalid opcode",
        "name error", "immutable assignment", "duplicate binding", "scope error",
        "arithmetic error", "index error", "key error", "arity error",
        "return error", "call depth", "module import error"
    };
    return (size_t)c < sizeof(names) / sizeof(names[0])
        ? names[c] : "unknown VM error";
}
static bool grow_array(void **items, size_t *capacity, size_t need, size_t item_size) {
    if (need <= *capacity) return true;
    size_t next = *capacity ? *capacity : 8U;
    while (next < need) {
        if (next > SIZE_MAX / 2U) { next = need; break; }
        next *= 2U;
    }
    if (next > SIZE_MAX / item_size) return false;
    void *memory = realloc(*items, next * item_size);
    if (!memory) return false;
    *items = memory; *capacity = next; return true;
}
static bool compile_source(const char *path, SokNativeProgram **program_out) {
    size_t length = 0U;
    char *source = read_source(path, &length);
    if (!source) {
        fprintf(stderr, "SOK: cannot read '%s': %s\n", path, strerror(errno));
        return false;
    }
    SokTokenArray tokens = {0};
    SokLexResult lex = sok_lex(source, length, &tokens);
    if (lex.code != SOK_LEX_OK) {
        fprintf(stderr, "SOK lexical error in '%s' at %zu:%zu (code %d)\n",
                path, lex.line, lex.column, (int)lex.code);
        free(source); sok_token_array_destroy(&tokens); return false;
    }
    SokAstNode *ast = NULL;
    SokParseResult parse = sok_parse(&tokens, &ast);
    if (parse.code != SOK_PARSE_OK) {
        fprintf(stderr, "SOK syntax error in '%s' at %zu:%zu (code %d, expected %s, got %s)\n",
                path, parse.line, parse.column, (int)parse.code,
                sok_token_kind_name(parse.expected), sok_token_kind_name(parse.actual));
        sok_token_array_destroy(&tokens); free(source); return false;
    }
    SokCompileResult compiled = sok_compile_native(ast, program_out);
    if (compiled.code != SOK_COMPILE_OK) {
        fprintf(stderr, "SOK compile error in '%s' at %zu:%zu (code %d, AST %s)\n",
                path, compiled.node_line, compiled.node_column,
                (int)compiled.code, sok_ast_kind_name(compiled.node_kind));
        sok_ast_destroy(ast); sok_token_array_destroy(&tokens); free(source); return false;
    }
    sok_ast_destroy(ast); sok_token_array_destroy(&tokens); free(source);
    return true;
}
static bool valid_module_name(const char *name, size_t length) {
    if (length == 0U || !((name[0] >= 'a' && name[0] <= 'z') ||
        (name[0] >= 'A' && name[0] <= 'Z') || name[0] == '_')) return false;
    for (size_t i = 1U; i < length; i++) {
        char c = name[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '_')) return false;
    }
    return true;
}
static bool path_inside_root(const char *root, const char *path) {
    size_t length = strlen(root);
    if (length == 1U && root[0] == '/') return path[0] == '/';
    if (strncmp(root, path, length) != 0) return false;
    return path[length] == '\0' || path[length] == '/';
}
static bool module_file_is_valid(ModuleLoader *loader, const char *name,
                                   size_t name_length, const char *resolved,
                                   bool allow_project_root) {
    struct stat info;
    if (stat(resolved, &info) != 0 || !S_ISREG(info.st_mode)) {
        (void)snprintf(loader->error, sizeof(loader->error),
                       "module '%.*s' is not a regular file",
                       (int)name_length, name);
        return false;
    }
    if ((allow_project_root && path_inside_root(loader->root_path, resolved)) ||
        (loader->stdlib_path[0] != '\0' &&
         path_inside_root(loader->stdlib_path, resolved))) return true;
    (void)snprintf(loader->error, sizeof(loader->error),
                   "module path escapes configured roots");
    return false;
}
static bool build_module_candidate(char candidate[PATH_MAX], const char *directory,
                                  const char *name, size_t name_length) {
    int written = snprintf(candidate, PATH_MAX, "%s/%.*s.sok",
                           directory, (int)name_length, name);
    return written >= 0 && (size_t)written < PATH_MAX;
}
static bool resolve_module_path(ModuleLoader *loader, const char *name,
                                size_t name_length, char resolved[PATH_MAX]) {
    char candidate[PATH_MAX], directory[PATH_MAX];
    const char *slash;
    size_t directory_length;
    if (!valid_module_name(name, name_length)) {
        (void)snprintf(loader->error, sizeof(loader->error),
                       "invalid module name (only ASCII identifiers are allowed)");
        return false;
    }
    slash = strrchr(loader->current_source_path, '/');
    directory_length = slash ? (size_t)(slash - loader->current_source_path) : 1U;
    if (slash) {
        if (directory_length >= sizeof(directory)) {
            (void)snprintf(loader->error, sizeof(loader->error), "module directory path is too long");
            return false;
        }
        memcpy(directory, loader->current_source_path, directory_length);
        directory[directory_length] = '\0';
    } else strcpy(directory, ".");
    if (!build_module_candidate(candidate, directory, name, name_length)) {
        (void)snprintf(loader->error, sizeof(loader->error), "module path is too long");
        return false;
    }
    if (realpath(candidate, resolved))
        return module_file_is_valid(loader, name, name_length, resolved, true);
    if (errno != ENOENT && errno != ENOTDIR) {
        (void)snprintf(loader->error, sizeof(loader->error),
                       "cannot resolve local module '%.100s': %s", name, strerror(errno));
        return false;
    }
    if (loader->stdlib_path[0] == '\0') {
        (void)snprintf(loader->error, sizeof(loader->error),
                       "module '%.100s' not found at '%.300s'", name, candidate);
        return false;
    }
    if (!build_module_candidate(candidate, loader->stdlib_path, name, name_length)) {
        (void)snprintf(loader->error, sizeof(loader->error), "standard library module path is too long");
        return false;
    }
    if (!realpath(candidate, resolved)) {
        (void)snprintf(loader->error, sizeof(loader->error),
                       "module '%.100s' not found in local directory or standard library", name);
        return false;
    }
    if (!path_inside_root(loader->stdlib_path, resolved)) {
        (void)snprintf(loader->error, sizeof(loader->error),
                       "standard library module path escapes configured standard library root");
        return false;
    }
    return module_file_is_valid(loader, name, name_length, resolved, false);
}
static bool module_import(void *context, SokRuntime *runtime,
                          const char *module_name, size_t module_name_length,
                          SokValue importing_environment) {
    ModuleLoader *loader = (ModuleLoader *)context;
    char resolved[PATH_MAX];
    if (!resolve_module_path(loader, module_name, module_name_length, resolved))
        return false;
    for (size_t i = 0U; i < loader->loading_count; i++) {
        if (strcmp(loader->loading[i], resolved) == 0) {
            (void)snprintf(loader->error, sizeof(loader->error),
                           "cyclic module import detected");
            return false;
        }
    }
    for (size_t i = 0U; i < loader->cache_count; i++) {
        if (strcmp(loader->cache[i].path, resolved) == 0) {
            SokEnvironmentImportResult imported = sok_environment_import_bindings(
                runtime, importing_environment, loader->cache[i].environment);
            if (imported != SOK_ENVIRONMENT_IMPORT_OK) {
                (void)snprintf(loader->error, sizeof(loader->error),
                    imported == SOK_ENVIRONMENT_IMPORT_CONFLICT
                    ? "module export conflicts with an existing local binding"
                    : "cannot import cached module bindings");
                return false;
            }
            return true;
        }
    }
    if (!grow_array((void **)&loader->loading, &loader->loading_capacity,
                    loader->loading_count + 1U, sizeof(*loader->loading))) {
        (void)snprintf(loader->error, sizeof(loader->error), "out of memory tracking module imports");
        return false;
    }
    char *active_path = strdup(resolved);
    if (!active_path) {
        (void)snprintf(loader->error, sizeof(loader->error), "out of memory tracking module path");
        return false;
    }
    loader->loading[loader->loading_count++] = active_path;

    SokValue module_environment = sok_environment_new(runtime, loader->global_environment);
    if (sok_value_type(module_environment) != SOK_VALUE_OBJECT ||
        !sok_root_push(runtime, module_environment)) {
        (void)snprintf(loader->error, sizeof(loader->error), "cannot allocate module environment");
        goto failed;
    }
    if (!sok_list_append(runtime, loader->cache_roots, module_environment)) {
        (void)sok_root_pop(runtime, 1U);
        (void)snprintf(loader->error, sizeof(loader->error), "cannot retain module environment");
        goto failed;
    }
    (void)sok_root_pop(runtime, 1U);

    SokNativeProgram *program = NULL;
    if (!compile_source(resolved, &program)) {
        (void)snprintf(loader->error, sizeof(loader->error), "failed to compile imported module");
        goto failed;
    }
    char previous_path[PATH_MAX];
    memcpy(previous_path, loader->current_source_path, sizeof(previous_path));
    (void)snprintf(loader->current_source_path, sizeof(loader->current_source_path), "%s", resolved);
    SokVMResult execution = sok_vm_execute_in_environment_with_importer(
        runtime, sok_native_program_bytecode(program), module_environment,
        output_value, runtime, module_import, loader);
    memcpy(loader->current_source_path, previous_path, sizeof(previous_path));
    sok_native_program_destroy(program);
    if (execution.code != SOK_VM_OK) {
        if (loader->error[0] == '\0')
            (void)snprintf(loader->error, sizeof(loader->error),
                           "imported module failed: %s", vm_error(execution.code));
        goto failed;
    }
    if (!grow_array((void **)&loader->cache, &loader->cache_capacity,
                    loader->cache_count + 1U, sizeof(*loader->cache))) {
        (void)snprintf(loader->error, sizeof(loader->error), "out of memory caching module");
        goto failed;
    }
    char *cached_path = strdup(resolved);
    if (!cached_path) {
        (void)snprintf(loader->error, sizeof(loader->error), "out of memory caching module path");
        goto failed;
    }
    loader->cache[loader->cache_count++] = (ModuleCacheEntry){cached_path, module_environment};
    SokEnvironmentImportResult imported = sok_environment_import_bindings(
        runtime, importing_environment, module_environment);
    if (imported != SOK_ENVIRONMENT_IMPORT_OK) {
        (void)snprintf(loader->error, sizeof(loader->error),
            imported == SOK_ENVIRONMENT_IMPORT_CONFLICT
            ? "module export conflicts with an existing local binding"
            : "cannot import module bindings");
        loader->cache_count--;
        free(cached_path);
        goto failed;
    }
    free(loader->loading[--loader->loading_count]);
    return true;

failed:
    free(loader->loading[--loader->loading_count]);
    return false;
}
static void loader_destroy(ModuleLoader *loader) {
    for (size_t i = 0U; i < loader->cache_count; i++) free(loader->cache[i].path);
    for (size_t i = 0U; i < loader->loading_count; i++) free(loader->loading[i]);
    free(loader->cache); free(loader->loading);
}
static int run_file(const char *path, const char *stdlib_directory) {
    char canonical[PATH_MAX], root[PATH_MAX], canonical_stdlib[PATH_MAX] = "";
    if (!realpath(path, canonical)) {
        fprintf(stderr, "SOK: cannot resolve '%s': %s\n", path, strerror(errno));
        return 66;
    }
    if (stdlib_directory != NULL) {
        struct stat stdlib_info;
        if (!realpath(stdlib_directory, canonical_stdlib)) {
            fprintf(stderr, "SOK: cannot resolve standard library directory '%s': %s\n",
                    stdlib_directory, strerror(errno));
            return 64;
        }
        if (stat(canonical_stdlib, &stdlib_info) != 0) {
            fprintf(stderr, "SOK: cannot inspect standard library directory '%s': %s\n",
                    canonical_stdlib, strerror(errno));
            return 64;
        }
        if (!S_ISDIR(stdlib_info.st_mode)) {
            fprintf(stderr, "SOK: standard library path is not a directory: '%s'\n",
                    canonical_stdlib);
            return 64;
        }
    }
    (void)snprintf(root, sizeof(root), "%s", canonical);
    char *last_slash = strrchr(root, '/');
    if (!last_slash) strcpy(root, ".");
    else if (last_slash == root) last_slash[1] = '\0';
    else *last_slash = '\0';

    SokNativeProgram *program = NULL;
    if (!compile_source(canonical, &program)) return 65;
    SokRuntime *runtime = sok_runtime_new();
    if (!runtime) {
        fputs("SOK: cannot create runtime\n", stderr);
        sok_native_program_destroy(program); return 70;
    }
    ModuleLoader loader;
    memset(&loader, 0, sizeof(loader));
    loader.runtime = runtime;
    (void)snprintf(loader.root_path, sizeof(loader.root_path), "%s", root);
    (void)snprintf(loader.stdlib_path, sizeof(loader.stdlib_path), "%s", canonical_stdlib);
    (void)snprintf(loader.current_source_path, sizeof(loader.current_source_path), "%s", canonical);
    size_t root_base = sok_root_depth(runtime);
    int status = 0;
    loader.global_environment = sok_environment_new(runtime, sok_null());
    if (sok_value_type(loader.global_environment) != SOK_VALUE_OBJECT ||
        !sok_root_push(runtime, loader.global_environment)) {
        fputs("SOK: cannot initialize global environment\n", stderr);
        status = 70;
    } else {
        loader.cache_roots = sok_list_new(runtime);
        if (sok_value_type(loader.cache_roots) != SOK_VALUE_OBJECT ||
            !sok_root_push(runtime, loader.cache_roots)) {
            fputs("SOK: cannot initialize module cache roots\n", stderr);
            status = 70;
        } else {
            SokVMResult result = sok_vm_execute_in_environment_with_importer(
                runtime, sok_native_program_bytecode(program), loader.global_environment,
                output_value, runtime, module_import, &loader);
            if (result.code != SOK_VM_OK) {
                if (loader.error[0] != '\0')
                    fprintf(stderr, "SOK import error: %s\n", loader.error);
                else
                    fprintf(stderr, "SOK runtime error at instruction %zu: %s\n",
                            result.instruction_offset, vm_error(result.code));
                status = 70;
            }
        }
    }
    (void)sok_root_pop(runtime, sok_root_depth(runtime) - root_base);
    (void)sok_gc_collect(runtime);
    loader_destroy(&loader);
    sok_runtime_destroy(runtime);
    sok_native_program_destroy(program);
    return status;
}
static int run_bytecode_file(const char *path) {
    size_t length = 0U;
    char *bytes = read_source(path, &length);
    if (bytes == NULL) {
        fprintf(stderr, "SOK: cannot read bytecode file '%s': %s\\n",
                path, strerror(errno));
        return 66;
    }
    SokBytecodeCodecResult decoded_result = {SOK_BC_CODEC_INVALID_ARGUMENT, 0U};
    SokBytecodeImage *image = sok_bytecode_decode(
        (const uint8_t *)bytes, length, &decoded_result);
    free(bytes);
    if (image == NULL) {
        fprintf(stderr, "SOK: invalid bytecode file '%s' at byte %zu (codec error %d)\\n",
                path, decoded_result.offset, (int)decoded_result.code);
        return 65;
    }
    SokRuntime *runtime = sok_runtime_new();
    if (runtime == NULL) {
        fputs("SOK: cannot create runtime\\n", stderr);
        sok_bytecode_image_release(image);
        return 70;
    }
    const SokBytecodeProgram *program = sok_bytecode_image_program(image);
    SokVMResult result = sok_vm_execute(runtime, program, output_value, runtime);
    if (result.code != SOK_VM_OK) {
        fprintf(stderr, "SOK bytecode runtime error at instruction %zu: %s\\n",
                result.instruction_offset, vm_error(result.code));
    }
    (void)sok_gc_collect(runtime);
    sok_runtime_destroy(runtime);
    sok_bytecode_image_release(image);
    return result.code == SOK_VM_OK ? 0 : 70;
}

int main(int argc, char **argv) {
    if (argc == 3 && strcmp(argv[1], "run") == 0)
        return run_file(argv[2], NULL);
    if (argc == 5 && strcmp(argv[1], "run") == 0 &&
        strcmp(argv[2], "--stdlib") == 0)
        return run_file(argv[4], argv[3]);
    if (argc == 3 && strcmp(argv[1], "run-bytecode") == 0)
        return run_bytecode_file(argv[2]);
    fprintf(stderr, "Usage: sok run [--stdlib <directory>] <file.sok>\\n"
                    "       sok run-bytecode <file.sokbc>\\n");
    return 64;
}
