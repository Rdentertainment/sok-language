#define _XOPEN_SOURCE 700
#include "sok_compiler.h"
#include "sok_lexer.h"
#include "sok_vm.h"
#include <errno.h>
#include <limits.h>
#include <math.h>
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
    bool bytecode_modules_only;
} ModuleLoader;

static void print_bytecode_runtime_error(const SokBytecodeProgram *program,
                                         SokVMResult result);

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
                                  const char *name, size_t name_length,
                                  const char *extension) {
    int written = snprintf(candidate, PATH_MAX, "%s/%.*s%s",
                           directory, (int)name_length, name, extension);
    return written >= 0 && (size_t)written < PATH_MAX;
}
static bool resolve_module_candidate(ModuleLoader *loader, const char *directory,
                                     const char *name, size_t name_length,
                                     const char *extension, bool allow_project_root,
                                     char resolved[PATH_MAX]) {
    char candidate[PATH_MAX];
    if (!build_module_candidate(candidate, directory, name, name_length, extension)) {
        (void)snprintf(loader->error, sizeof(loader->error), "module path is too long");
        return false;
    }
    if (!realpath(candidate, resolved)) {
        if (errno == ENOENT || errno == ENOTDIR) return false;
        (void)snprintf(loader->error, sizeof(loader->error),
                       "cannot resolve module '%.100s': %s", name, strerror(errno));
        return false;
    }
    return module_file_is_valid(loader, name, name_length, resolved, allow_project_root);
}
static bool resolve_module_path(ModuleLoader *loader, const char *name,
                                size_t name_length, char resolved[PATH_MAX]) {
    char directory[PATH_MAX];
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

    /* Prefer precompiled modules, but preserve source compatibility as fallback. */
    if (resolve_module_candidate(loader, directory, name, name_length,
                                 ".sokbc", true, resolved)) return true;
    if (loader->error[0] != '\0') return false;
    if (!loader->bytecode_modules_only) {
        if (resolve_module_candidate(loader, directory, name, name_length,
                                     ".sok", true, resolved)) return true;
        if (loader->error[0] != '\0') return false;
    }

    if (loader->stdlib_path[0] != '\0') {
        if (resolve_module_candidate(loader, loader->stdlib_path, name, name_length,
                                     ".sokbc", false, resolved)) return true;
        if (loader->error[0] != '\0') return false;
        if (!loader->bytecode_modules_only) {
            if (resolve_module_candidate(loader, loader->stdlib_path, name, name_length,
                                         ".sok", false, resolved)) return true;
            if (loader->error[0] != '\0') return false;
        }
    }
    (void)snprintf(loader->error, sizeof(loader->error),
                   loader->bytecode_modules_only
                   ? "bytecode-only mode: module '%.100s' has no .sokbc artifact in configured roots"
                   : "module '%.100s' not found in local directory or standard library", name);
    return false;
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
    SokBytecodeImage *module_image = NULL;
    const SokBytecodeProgram *module_bytecode = NULL;
    size_t resolved_length = strlen(resolved);
    bool is_bytecode = resolved_length >= 6U &&
                       strcmp(resolved + resolved_length - 6U, ".sokbc") == 0;
    if (is_bytecode) {
        size_t byte_length = 0U;
        char *bytes = read_source(resolved, &byte_length);
        if (bytes == NULL) {
            (void)snprintf(loader->error, sizeof(loader->error),
                           "cannot read bytecode module: %s", strerror(errno));
            goto failed;
        }
        SokBytecodeCodecResult decoded = {SOK_BC_CODEC_INVALID_ARGUMENT, 0U};
        module_image = sok_bytecode_decode((const uint8_t *)bytes, byte_length, &decoded);
        free(bytes);
        if (module_image == NULL) {
            (void)snprintf(loader->error, sizeof(loader->error),
                           "invalid bytecode module at byte %zu (codec error %d)",
                           decoded.offset, (int)decoded.code);
            goto failed;
        }
        module_bytecode = sok_bytecode_image_program(module_image);
    } else {
        if (!compile_source(resolved, &program)) {
            (void)snprintf(loader->error, sizeof(loader->error),
                           "failed to compile imported source module");
            goto failed;
        }
        module_bytecode = sok_native_program_bytecode(program);
    }
    char previous_path[PATH_MAX];
    memcpy(previous_path, loader->current_source_path, sizeof(previous_path));
    (void)snprintf(loader->current_source_path, sizeof(loader->current_source_path), "%s", resolved);
    SokVMResult execution = sok_vm_execute_in_environment_with_importer(
        runtime, module_bytecode, module_environment,
        output_value, runtime, module_import, loader);
    memcpy(loader->current_source_path, previous_path, sizeof(previous_path));
    sok_native_program_destroy(program);
    sok_bytecode_image_release(module_image);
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
static int run_bytecode_file(const char *path, const char *stdlib_directory) {
    char canonical[PATH_MAX], root[PATH_MAX], canonical_stdlib[PATH_MAX] = "";
    if (!realpath(path, canonical)) {
        fprintf(stderr, "SOK: cannot resolve bytecode file '%s': %s\n", path, strerror(errno));
        return 66;
    }
    if (stdlib_directory != NULL) {
        struct stat stdlib_info;
        if (!realpath(stdlib_directory, canonical_stdlib) ||
            stat(canonical_stdlib, &stdlib_info) != 0 || !S_ISDIR(stdlib_info.st_mode)) {
            fprintf(stderr, "SOK: invalid standard library directory '%s'\n",
                    stdlib_directory);
            return 64;
        }
    }
    (void)snprintf(root, sizeof(root), "%s", canonical);
    char *last_slash = strrchr(root, '/');
    if (!last_slash) strcpy(root, ".");
    else if (last_slash == root) last_slash[1] = '\0';
    else *last_slash = '\0';

    size_t length = 0U;
    char *bytes = read_source(canonical, &length);
    if (bytes == NULL) {
        fprintf(stderr, "SOK: cannot read bytecode file '%s': %s\n",
                canonical, strerror(errno));
        return 66;
    }
    SokBytecodeCodecResult decoded_result = {SOK_BC_CODEC_INVALID_ARGUMENT, 0U};
    SokBytecodeImage *image = sok_bytecode_decode(
        (const uint8_t *)bytes, length, &decoded_result);
    free(bytes);
    if (image == NULL) {
        fprintf(stderr, "SOK: invalid bytecode file '%s' at byte %zu (codec error %d)\n",
                canonical, decoded_result.offset, (int)decoded_result.code);
        return 65;
    }
    SokRuntime *runtime = sok_runtime_new();
    if (runtime == NULL) {
        fputs("SOK: cannot create runtime\n", stderr);
        sok_bytecode_image_release(image);
        return 70;
    }

    ModuleLoader loader;
    memset(&loader, 0, sizeof(loader));
    loader.runtime = runtime;
    (void)snprintf(loader.root_path, sizeof(loader.root_path), "%s", root);
    (void)snprintf(loader.stdlib_path, sizeof(loader.stdlib_path), "%s", canonical_stdlib);
    (void)snprintf(loader.current_source_path, sizeof(loader.current_source_path),
                   "%s", canonical);
    size_t root_base = sok_root_depth(runtime);
    int status = 0;
    loader.global_environment = sok_environment_new(runtime, sok_null());
    if (sok_value_type(loader.global_environment) != SOK_VALUE_OBJECT ||
        !sok_root_push(runtime, loader.global_environment)) {
        fputs("SOK: cannot initialize bytecode global environment\n", stderr);
        status = 70;
    } else {
        loader.cache_roots = sok_list_new(runtime);
        if (sok_value_type(loader.cache_roots) != SOK_VALUE_OBJECT ||
            !sok_root_push(runtime, loader.cache_roots)) {
            fputs("SOK: cannot initialize bytecode module cache roots\n", stderr);
            status = 70;
        } else {
            const SokBytecodeProgram *program = sok_bytecode_image_program(image);
            SokVMResult result = sok_vm_execute_in_environment_with_importer(
                runtime, program, loader.global_environment,
                output_value, runtime, module_import, &loader);
            if (result.code != SOK_VM_OK) {
                if (loader.error[0] != '\0')
                    fprintf(stderr, "SOK bytecode import error: %s\n", loader.error);
                else
                    print_bytecode_runtime_error(program, result);
                status = 70;
            }
        }
    }
    (void)sok_root_pop(runtime, sok_root_depth(runtime) - root_base);
    (void)sok_gc_collect(runtime);
    loader_destroy(&loader);
    sok_runtime_destroy(runtime);
    sok_bytecode_image_release(image);
    return status;
}

static bool dictionary_field(SokRuntime *runtime, SokValue dictionary,
                             const char *name, SokValue *out) {
    SokValue key = sok_string(runtime, name, strlen(name));
    if (sok_value_type(key) != SOK_VALUE_OBJECT) return false;
    return sok_dictionary_get(runtime, dictionary, key, out);
}

static void print_compiler_diagnostics(SokRuntime *runtime, SokValue descriptor) {
    SokValue value;
    if (dictionary_field(runtime, descriptor, "stage", &value)) {
        const char *text = NULL;
        size_t length = 0U;
        if (sok_value_as_string(value, &text, &length)) {
            fputs("SOK compiler stage: ", stderr);
            fwrite(text, 1U, length, stderr);
            fputc('\n', stderr);
        }
    }
    if (dictionary_field(runtime, descriptor, "error", &value)) {
        const char *text = NULL;
        size_t length = 0U;
        if (sok_value_as_string(value, &text, &length)) {
            fputs("SOK compiler error: ", stderr);
            fwrite(text, 1U, length, stderr);
            fputc('\n', stderr);
        } else {
            SokValue message_value, line_value, column_value;
            if (dictionary_field(runtime, value, "message", &message_value) &&
                sok_value_as_string(message_value, &text, &length)) {
                fputs("SOK compiler parse error", stderr);
                if (dictionary_field(runtime, value, "line", &line_value) &&
                    dictionary_field(runtime, value, "column", &column_value)) {
                    double line = 0.0, column = 0.0;
                    if (sok_value_as_number(line_value, &line) &&
                        sok_value_as_number(column_value, &column))
                        fprintf(stderr, " at %g:%g", line, column);
                }
                fputs(": ", stderr);
                fwrite(text, 1U, length, stderr);
                fputc('\n', stderr);
            }
        }
    }
    if (!dictionary_field(runtime, descriptor, "errors", &value) ||
        sok_object_type(value) != SOK_OBJECT_LIST) return;
    size_t count = sok_list_length(runtime, value);
    for (size_t i = 0U; i < count; i++) {
        SokValue item, message_value, line_value, column_value;
        if (!sok_list_get(runtime, value, i, &item) ||
            !dictionary_field(runtime, item, "message", &message_value)) continue;
        const char *message = NULL;
        size_t message_length = 0U;
        if (!sok_value_as_string(message_value, &message, &message_length)) continue;
        fputs("SOK compiler diagnostic", stderr);
        if (dictionary_field(runtime, item, "line", &line_value) &&
            dictionary_field(runtime, item, "column", &column_value)) {
            double line = 0.0, column = 0.0;
            if (sok_value_as_number(line_value, &line) &&
                sok_value_as_number(column_value, &column))
                fprintf(stderr, " at %g:%g", line, column);
        }
        fputs(": ", stderr);
        fwrite(message, 1U, message_length, stderr);
        fputc('\n', stderr);
    }
}
static bool number_u32(SokValue value, uint32_t *out) {
    double number = 0.0;
    if (!sok_value_as_number(value, &number) || !isfinite(number) ||
        number < 0.0 || number > (double)UINT32_MAX ||
        number != (double)(uint32_t)number) return false;
    *out = (uint32_t)number;
    return true;
}
static bool field_u32(SokRuntime *runtime, SokValue dictionary,
                      const char *name, uint32_t *out) {
    SokValue value;
    return dictionary_field(runtime, dictionary, name, &value) &&
           number_u32(value, out);
}
static bool list_item(SokRuntime *runtime, SokValue list, size_t index,
                      SokValue *out) {
    return sok_list_get(runtime, list, index, out);
}
static bool allocation_size_valid(size_t count, size_t item_size) {
    return item_size != 0U && count <= SIZE_MAX / item_size;
}
static void descriptor_destroy(SokBytecodeProgram *program) {
    if (program == NULL) return;
    SokBytecodePrototype *prototypes = (SokBytecodePrototype *)program->prototypes;
    if (prototypes != NULL) {
        for (size_t i = 0U; i < program->prototype_count; i++)
            free((void *)prototypes[i].parameter_constants);
    }
    free((void *)program->constants);
    free((void *)program->instructions);
    free(prototypes);
    free((void *)program->source_map);
    memset(program, 0, sizeof(*program));
}
static bool descriptor_to_bytecode(SokRuntime *runtime, SokValue descriptor,
                                   SokBytecodeProgram *program) {
    SokValue ok_value, constants, instructions, prototypes, source_map;
    uint32_t version;
    memset(program, 0, sizeof(*program));
    if (!dictionary_field(runtime, descriptor, "ok", &ok_value) ||
        ok_value.type != SOK_VALUE_BOOL || !ok_value.as.boolean ||
        !field_u32(runtime, descriptor, "version", &version) ||
        !dictionary_field(runtime, descriptor, "constants", &constants) ||
        !dictionary_field(runtime, descriptor, "instructions", &instructions) ||
        !dictionary_field(runtime, descriptor, "prototypes", &prototypes) ||
        !dictionary_field(runtime, descriptor, "source_map", &source_map) ||
        sok_object_type(constants) != SOK_OBJECT_LIST ||
        sok_object_type(instructions) != SOK_OBJECT_LIST ||
        sok_object_type(prototypes) != SOK_OBJECT_LIST ||
        sok_object_type(source_map) != SOK_OBJECT_LIST) return false;

    program->version = version;
    program->constant_count = sok_list_length(runtime, constants);
    program->instruction_count = sok_list_length(runtime, instructions);
    program->prototype_count = sok_list_length(runtime, prototypes);
    program->source_map_count = sok_list_length(runtime, source_map);
    if (program->constant_count > SIZE_MAX / sizeof(SokBytecodeConstant) ||
        program->instruction_count > SIZE_MAX / sizeof(SokBytecodeInstruction) ||
        program->prototype_count > SIZE_MAX / sizeof(SokBytecodePrototype) ||
        program->source_map_count > SIZE_MAX / sizeof(SokBytecodeSourceLocation))
        goto invalid;
    program->constants = calloc(program->constant_count ? program->constant_count : 1U,
                                sizeof(SokBytecodeConstant));
    program->instructions = calloc(program->instruction_count ? program->instruction_count : 1U,
                                    sizeof(SokBytecodeInstruction));
    program->prototypes = calloc(program->prototype_count ? program->prototype_count : 1U,
                                 sizeof(SokBytecodePrototype));
    program->source_map = calloc(program->source_map_count ? program->source_map_count : 1U,
                                 sizeof(SokBytecodeSourceLocation));
    if (!program->constants || !program->instructions ||
        !program->prototypes || !program->source_map) goto invalid;

    SokBytecodeConstant *cs = (SokBytecodeConstant *)program->constants;
    for (size_t i = 0U; i < program->constant_count; i++) {
        SokValue item, value;
        uint32_t type;
        if (!list_item(runtime, constants, i, &item) ||
            !field_u32(runtime, item, "type", &type) ||
            !dictionary_field(runtime, item, "value", &value)) goto invalid;
        if (type == SOK_BC_NULL) {
            if (sok_value_type(value) != SOK_VALUE_NULL) goto invalid;
            cs[i].type = SOK_BC_NULL;
        } else if (type == SOK_BC_BOOL) {
            cs[i].type = SOK_BC_BOOL;
            if (!sok_value_as_bool(value, &cs[i].as.boolean)) goto invalid;
        } else if (type == SOK_BC_NUMBER) {
            cs[i].type = SOK_BC_NUMBER;
            if (!sok_value_as_number(value, &cs[i].as.number)) goto invalid;
        } else if (type == SOK_BC_STRING) {
            cs[i].type = SOK_BC_STRING;
            if (!sok_value_as_string(value, &cs[i].as.string.bytes,
                                     &cs[i].as.string.length)) goto invalid;
        } else goto invalid;
    }

    SokBytecodeInstruction *ins = (SokBytecodeInstruction *)program->instructions;
    for (size_t i = 0U; i < program->instruction_count; i++) {
        SokValue item;
        uint32_t opcode;
        if (!list_item(runtime, instructions, i, &item) ||
            !field_u32(runtime, item, "opcode", &opcode) ||
            !field_u32(runtime, item, "a", &ins[i].a) ||
            !field_u32(runtime, item, "b", &ins[i].b)) goto invalid;
        ins[i].opcode = (SokBytecodeOpcode)opcode;
    }

    SokBytecodePrototype *ps = (SokBytecodePrototype *)program->prototypes;
    for (size_t i = 0U; i < program->prototype_count; i++) {
        SokValue item, params;
        uint32_t count, start, end;
        if (!list_item(runtime, prototypes, i, &item) ||
            !field_u32(runtime, item, "name_constant", &ps[i].name_constant) ||
            !field_u32(runtime, item, "parameter_count", &count) ||
            !field_u32(runtime, item, "start", &start) ||
            !field_u32(runtime, item, "end", &end) ||
            !dictionary_field(runtime, item, "parameter_constants", &params) ||
            sok_object_type(params) != SOK_OBJECT_LIST ||
            sok_list_length(runtime, params) != (size_t)count ||
            (uint32_t)(size_t)count != count ||
            !allocation_size_valid((size_t)count, sizeof(uint32_t))) goto invalid;
        ps[i].parameter_count = count;
        ps[i].start = start;
        ps[i].end = end;
        uint32_t *indices = count ? malloc((size_t)count * sizeof(uint32_t)) : NULL;
        if (count && !indices) goto invalid;
        ps[i].parameter_constants = indices;
        for (size_t j = 0U; j < (size_t)count; j++) {
            SokValue parameter;
            if (!list_item(runtime, params, j, &parameter) ||
                !number_u32(parameter, &indices[j])) goto invalid;
        }
    }

    SokBytecodeSourceLocation *locations = (SokBytecodeSourceLocation *)program->source_map;
    for (size_t i = 0U; i < program->source_map_count; i++) {
        SokValue item, source_line;
        if (!list_item(runtime, source_map, i, &item) ||
            !field_u32(runtime, item, "line", &locations[i].line) ||
            !field_u32(runtime, item, "column", &locations[i].column) ||
            !dictionary_field(runtime, item, "source_line", &source_line)) goto invalid;
        if (sok_value_type(source_line) == SOK_VALUE_NULL) {
            locations[i].source_line = NULL;
            locations[i].source_line_length = 0U;
        } else if (!sok_value_as_string(source_line, &locations[i].source_line,
                                        &locations[i].source_line_length)) goto invalid;
    }
    return true;

invalid:
    descriptor_destroy(program);
    return false;
}
static bool write_bytecode_file(const char *path, const uint8_t *bytes, size_t length) {
    FILE *file = fopen(path, "wb");
    if (file == NULL) return false;
    bool ok = fwrite(bytes, 1U, length, file) == length;
    if (fclose(file) != 0) ok = false;
    return ok;
}
static bool provide_source_lines(SokRuntime *runtime, SokValue environment,
                                   const char *source, size_t length) {
    size_t root_base = sok_root_depth(runtime);
    SokValue lines = sok_list_new(runtime);
    if (sok_value_type(lines) != SOK_VALUE_OBJECT || !sok_root_push(runtime, lines))
        goto failed;

    size_t start = 0U;
    for (size_t i = 0U; i <= length; i++) {
        if (i != length && source[i] != '\n') continue;
        size_t end = i;
        if (end > start && source[end - 1U] == '\r') end--;
        SokValue line = sok_string(runtime, source + start, end - start);
        if (sok_value_type(line) != SOK_VALUE_OBJECT || !sok_root_push(runtime, line))
            goto failed;
        bool appended = sok_list_append(runtime, lines, line);
        (void)sok_root_pop(runtime, 1U);
        if (!appended) goto failed;
        start = i + 1U;
    }

    SokValue name = sok_string(runtime, "source_lines", 12U);
    if (sok_value_type(name) != SOK_VALUE_OBJECT || !sok_root_push(runtime, name))
        goto failed;
    bool defined = sok_environment_define(runtime, environment, name, lines);
    (void)sok_root_pop(runtime, 1U);
    (void)sok_root_pop(runtime, sok_root_depth(runtime) - root_base);
    return defined;

failed:
    (void)sok_root_pop(runtime, sok_root_depth(runtime) - root_base);
    return false;
}

static void print_bytecode_runtime_error(const SokBytecodeProgram *program,
                                         SokVMResult result) {
    if (result.instruction_offset < program->source_map_count) {
        const SokBytecodeSourceLocation *location =
            &program->source_map[result.instruction_offset];
        if (location->line > 0U && location->column > 0U &&
            location->source_line != NULL) {
            fprintf(stderr,
                    "SOK bytecode runtime error at line %u, column %u "
                    "(instruction %zu): %s\n",
                    location->line, location->column, result.instruction_offset,
                    vm_error(result.code));
            fputs("  ", stderr);
            if (location->source_line_length > 0U)
                fwrite(location->source_line, 1U, location->source_line_length, stderr);
            fputc('\n', stderr);
            fputs("  ", stderr);
            size_t spaces = (size_t)location->column - 1U;
            if (spaces > 200U) spaces = 200U;
            for (size_t i = 0U; i < spaces; i++) fputc(' ', stderr);
            fputs("^\n", stderr);
            return;
        }
    }
    fprintf(stderr, "SOK bytecode runtime error at instruction %zu: %s\n",
            result.instruction_offset, vm_error(result.code));
}

static int compile_native_file(const char *compiler_directory,
                               const char *source_path, const char *output_path,
                               const char *driver_bytecode_path,
                               bool bytecode_modules_only) {
    char compiler_root[PATH_MAX], source_canonical[PATH_MAX], driver_path[PATH_MAX];
    char driver_canonical[PATH_MAX], driver_bytecode_canonical[PATH_MAX] = "";
    struct stat info;
    if (!realpath(compiler_directory, compiler_root) ||
        stat(compiler_root, &info) != 0 || !S_ISDIR(info.st_mode)) {
        fprintf(stderr, "SOK: invalid compiler directory '%s'\n", compiler_directory);
        return 64;
    }
    if (!realpath(source_path, source_canonical)) {
        fprintf(stderr, "SOK: cannot resolve source '%s': %s\n", source_path, strerror(errno));
        return 66;
    }
    int written = snprintf(driver_path, sizeof(driver_path), "%s/compile_native.sok",
                           compiler_root);
    if (written < 0 || (size_t)written >= sizeof(driver_path) ||
        !realpath(driver_path, driver_canonical)) {
        fprintf(stderr, "SOK: compiler driver compile_native.sok not found in '%s'\n",
                compiler_root);
        return 66;
    }
    if (strcmp(source_canonical, output_path) == 0) {
        fputs("SOK: output path must not overwrite the source file\n", stderr);
        return 64;
    }
    size_t source_length = 0U;
    char *source = read_source(source_canonical, &source_length);
    if (source == NULL) {
        fprintf(stderr, "SOK: cannot read source '%s': %s\n", source_canonical, strerror(errno));
        return 66;
    }
    SokNativeProgram *driver_program = NULL;
    SokBytecodeImage *driver_image = NULL;
    const SokBytecodeProgram *driver_bytecode = NULL;
    if (driver_bytecode_path != NULL) {
        size_t driver_length = 0U;
        if (!realpath(driver_bytecode_path, driver_bytecode_canonical)) {
            fprintf(stderr, "SOK: cannot resolve driver bytecode '%s': %s\n",
                    driver_bytecode_path, strerror(errno));
            free(source);
            return 66;
        }
        char *driver_bytes = read_source(driver_bytecode_canonical, &driver_length);
        if (driver_bytes == NULL) {
            fprintf(stderr, "SOK: cannot read driver bytecode '%s': %s\n",
                    driver_bytecode_canonical, strerror(errno));
            free(source);
            return 66;
        }
        SokBytecodeCodecResult decoded = {SOK_BC_CODEC_INVALID_ARGUMENT, 0U};
        driver_image = sok_bytecode_decode((const uint8_t *)driver_bytes,
                                           driver_length, &decoded);
        free(driver_bytes);
        if (driver_image == NULL) {
            fprintf(stderr,
                    "SOK: invalid driver bytecode '%s' at byte %zu (codec error %d)\n",
                    driver_bytecode_canonical, decoded.offset, (int)decoded.code);
            free(source);
            return 65;
        }
        driver_bytecode = sok_bytecode_image_program(driver_image);
    } else {
        if (!compile_source(driver_canonical, &driver_program)) {
            free(source);
            return 65;
        }
        driver_bytecode = sok_native_program_bytecode(driver_program);
    }
    SokRuntime *runtime = sok_runtime_new();
    if (runtime == NULL) {
        free(source);
        sok_native_program_destroy(driver_program);
        sok_bytecode_image_release(driver_image);
        fputs("SOK: cannot create compiler runtime\n", stderr);
        return 70;
    }
    ModuleLoader loader;
    memset(&loader, 0, sizeof(loader));
    loader.runtime = runtime;
    loader.bytecode_modules_only = bytecode_modules_only;
    (void)snprintf(loader.root_path, sizeof(loader.root_path), "%s", compiler_root);
    (void)snprintf(loader.current_source_path, sizeof(loader.current_source_path),
                   "%s", driver_canonical);
    size_t root_base = sok_root_depth(runtime);
    int status = 70;
    loader.global_environment = sok_environment_new(runtime, sok_null());
    if (sok_value_type(loader.global_environment) != SOK_VALUE_OBJECT ||
        !sok_root_push(runtime, loader.global_environment)) {
        fputs("SOK: cannot initialize compiler environment\n", stderr);
        goto cleanup;
    }
    loader.cache_roots = sok_list_new(runtime);
    if (sok_value_type(loader.cache_roots) != SOK_VALUE_OBJECT ||
        !sok_root_push(runtime, loader.cache_roots)) {
        fputs("SOK: cannot initialize compiler module roots\n", stderr);
        goto cleanup;
    }
    SokValue source_value = sok_string(runtime, source, source_length);
    if (sok_value_type(source_value) != SOK_VALUE_OBJECT ||
        !sok_root_push(runtime, source_value)) {
        fputs("SOK: cannot root source text for SOK compiler\n", stderr);
        goto cleanup;
    }
    SokValue source_name = sok_string(runtime, "source_text", 11U);
    if (sok_value_type(source_name) != SOK_VALUE_OBJECT ||
        !sok_root_push(runtime, source_name) ||
        !sok_environment_define(runtime, loader.global_environment,
                                source_name, source_value)) {
        fputs("SOK: cannot provide source text to SOK compiler\n", stderr);
        goto cleanup;
    }
    if (!provide_source_lines(runtime, loader.global_environment, source, source_length)) {
        fputs("SOK: cannot provide source lines to SOK compiler\n", stderr);
        goto cleanup;
    }
    free(source);
    source = NULL;
    (void)sok_root_pop(runtime, 2U);
    SokVMResult execution = sok_vm_execute_in_environment_with_importer(
        runtime, driver_bytecode, loader.global_environment,
        output_value, runtime, module_import, &loader);
    if (execution.code != SOK_VM_OK) {
        if (loader.error[0] != '\0')
            fprintf(stderr, "SOK compiler import error: %s\n", loader.error);
        else
            fprintf(stderr, "SOK compiler runtime error at instruction %zu: %s\n",
                    execution.instruction_offset, vm_error(execution.code));
        goto cleanup;
    }
    SokValue result_name = sok_string(runtime, "native_code", 11U);
    SokValue descriptor;
    if (sok_value_type(result_name) != SOK_VALUE_OBJECT ||
        !sok_environment_get(runtime, loader.global_environment, result_name, &descriptor)) {
        fputs("SOK: compiler driver did not produce native_code\n", stderr);
        goto cleanup;
    }
    SokBytecodeProgram program;
    if (!descriptor_to_bytecode(runtime, descriptor, &program)) {
        print_compiler_diagnostics(runtime, descriptor);
        fputs("SOK: SOK-written compiler rejected the source or returned an invalid descriptor\n",
              stderr);
        goto cleanup;
    }
    uint8_t *encoded = NULL;
    size_t encoded_length = 0U;
    SokBytecodeCodecResult encoded_result =
        sok_bytecode_encode(&program, &encoded, &encoded_length);
    descriptor_destroy(&program);
    if (encoded_result.code != SOK_BC_CODEC_OK) {
        fprintf(stderr, "SOK: native bytecode encoding failed (code %d, offset %zu)\n",
                (int)encoded_result.code, encoded_result.offset);
        free(encoded);
        goto cleanup;
    }
    if (!write_bytecode_file(output_path, encoded, encoded_length)) {
        fprintf(stderr, "SOK: cannot write '%s': %s\n", output_path, strerror(errno));
        free(encoded);
        goto cleanup;
    }
    free(encoded);
    status = 0;
cleanup:
    free(source);
    (void)sok_root_pop(runtime, sok_root_depth(runtime) - root_base);
    (void)sok_gc_collect(runtime);
    loader_destroy(&loader);
    sok_runtime_destroy(runtime);
    sok_native_program_destroy(driver_program);
    sok_bytecode_image_release(driver_image);
    return status;
}

int main(int argc, char **argv) {
    if (argc == 3 && strcmp(argv[1], "run") == 0)
        return run_file(argv[2], NULL);
    if (argc == 5 && strcmp(argv[1], "run") == 0 &&
        strcmp(argv[2], "--stdlib") == 0)
        return run_file(argv[4], argv[3]);
    if (argc == 3 && strcmp(argv[1], "run-bytecode") == 0)
        return run_bytecode_file(argv[2], NULL);
    if (argc == 5 && strcmp(argv[1], "run-bytecode") == 0 &&
        strcmp(argv[2], "--stdlib") == 0)
        return run_bytecode_file(argv[4], argv[3]);
    if (argc == 6 && strcmp(argv[1], "compile-native") == 0 &&
        strcmp(argv[2], "--compiler") == 0)
        return compile_native_file(argv[3], argv[4], argv[5], NULL, false);
    if (argc == 8 && strcmp(argv[1], "compile-native") == 0 &&
        strcmp(argv[2], "--driver-bytecode") == 0 &&
        strcmp(argv[4], "--compiler") == 0)
        return compile_native_file(argv[5], argv[6], argv[7], argv[3], false);
    if (argc == 9 && strcmp(argv[1], "compile-native") == 0 &&
        strcmp(argv[2], "--driver-bytecode") == 0 &&
        strcmp(argv[4], "--bytecode-modules-only") == 0 &&
        strcmp(argv[5], "--compiler") == 0)
        return compile_native_file(argv[6], argv[7], argv[8], argv[3], true);
    fprintf(stderr, "Usage: sok run [--stdlib <directory>] <file.sok>\n"
                    "       sok run-bytecode [--stdlib <directory>] <file.sokbc>\n"
                    "       sok compile-native --compiler <directory> <source.sok> <output.sokbc>\n"
                    "       sok compile-native --driver-bytecode <driver.sokbc> --compiler <directory> <source.sok> <output.sokbc>\n"
                    "       sok compile-native --driver-bytecode <driver.sokbc> --bytecode-modules-only --compiler <directory> <source.sok> <output.sokbc>\n");
    return 64;
}
