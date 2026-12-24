#define _XOPEN_SOURCE 700
#include "sok_vm_loader.h"
#include "sok_byte_io.h"
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

typedef struct { char *path; SokValue environment; } CacheEntry;
typedef struct {
    SokRuntime *runtime;
    char root[PATH_MAX];
    char stdlib[PATH_MAX];
    char current[PATH_MAX];
    SokValue global;
    SokValue roots;
    CacheEntry *cache;
    size_t cache_count, cache_capacity;
    char **loading;
    size_t loading_count, loading_capacity;
    char error[768];
    SokVMOutputFn output;
    void *output_context;
    int io_root_fd;
    SokVMFileCapability file_capability;
} Loader;


static const char *vm_code_name(SokVMExecutionCode code) {
    static const char *const names[] = {
        "ok", "invalid argument", "invalid bytecode", "out of memory",
        "stack limit", "stack underflow", "type error", "invalid opcode",
        "name error", "immutable assignment", "duplicate binding", "scope error",
        "arithmetic error", "index error", "key error", "arity error",
        "return error", "call depth", "module import error",
        "file path error", "file not found", "file permission denied",
        "file resource limit", "file operation unsupported", "file I/O error",
        "file access unavailable"
    };
    size_t index = (size_t)code;
    return index < sizeof(names) / sizeof(names[0]) ? names[index] : "unknown VM error";
}

static SokVMExecutionCode map_file_io_code(SokByteIOCode code) {
    switch (code) {
    case SOK_BYTE_IO_OK: return SOK_VM_OK;
    case SOK_BYTE_IO_INVALID_ARGUMENT: return SOK_VM_FILE_PATH_ERROR;
    case SOK_BYTE_IO_RESOURCE_LIMIT: return SOK_VM_FILE_RESOURCE_LIMIT;
    case SOK_BYTE_IO_ALLOCATION_FAILURE: return SOK_VM_OUT_OF_MEMORY;
    case SOK_BYTE_IO_NOT_FOUND: return SOK_VM_FILE_NOT_FOUND;
    case SOK_BYTE_IO_PERMISSION_DENIED: return SOK_VM_FILE_PERMISSION_DENIED;
    case SOK_BYTE_IO_UNSUPPORTED_OPERATION: return SOK_VM_FILE_UNSUPPORTED;
    default: return SOK_VM_FILE_IO_ERROR;
    }
}
static SokVMExecutionCode loader_read_file(void *context, const char *path,
                                           size_t path_length, SokByteBuffer **out) {
    Loader *loader = (Loader *)context;
    if (loader == NULL || loader->io_root_fd < 0) return SOK_VM_FILE_ACCESS_UNAVAILABLE;
    return map_file_io_code(sok_byte_io_read_file_at(loader->io_root_fd, path,
        path_length, SOK_BYTE_BUFFER_MAX_SIZE, out));
}
static SokVMExecutionCode loader_write_file(void *context, const char *path,
                                            size_t path_length,
                                            const SokByteBuffer *buffer) {
    Loader *loader = (Loader *)context;
    if (loader == NULL || loader->io_root_fd < 0) return SOK_VM_FILE_ACCESS_UNAVAILABLE;
    return map_file_io_code(sok_byte_io_write_file_atomic_at(loader->io_root_fd,
        path, path_length, buffer));
}

static bool grow(void **items, size_t *capacity, size_t need, size_t item_size) {
    if (need <= *capacity) return true;
    size_t next = *capacity ? *capacity : 8U;
    while (next < need) {
        if (next > SIZE_MAX / 2U) { next = need; break; }
        next *= 2U;
    }
    if (item_size == 0U || next > SIZE_MAX / item_size) return false;
    void *memory = realloc(*items, next * item_size);
    if (!memory) return false;
    *items = memory; *capacity = next; return true;
}
static char *read_bytes(const char *path, size_t *length) {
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
static bool inside(const char *root, const char *path) {
    size_t n = strlen(root);
    if (n == 1U && root[0] == '/') return path[0] == '/';
    return strncmp(root, path, n) == 0 && (path[n] == '\0' || path[n] == '/');
}
static bool valid_name(const char *name, size_t length) {
    if (!length || !((name[0] >= 'a' && name[0] <= 'z') ||
        (name[0] >= 'A' && name[0] <= 'Z') || name[0] == '_')) return false;
    for (size_t i = 1U; i < length; i++) {
        char c = name[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '_')) return false;
    }
    return true;
}
static bool resolve_in(Loader *loader, const char *directory,
                       const char *name, size_t length, bool project,
                       char resolved[PATH_MAX]) {
    char candidate[PATH_MAX];
    int n = snprintf(candidate, sizeof(candidate), "%s/%.*s.sokbc",
                     directory, (int)length, name);
    if (n < 0 || (size_t)n >= sizeof(candidate)) {
        snprintf(loader->error, sizeof(loader->error), "module path is too long");
        return false;
    }
    if (!realpath(candidate, resolved)) {
        if (errno != ENOENT && errno != ENOTDIR)
            snprintf(loader->error, sizeof(loader->error),
                     "cannot resolve module '%.100s': %s", name, strerror(errno));
        return false;
    }
    struct stat info;
    if (stat(resolved, &info) != 0 || !S_ISREG(info.st_mode)) {
        snprintf(loader->error, sizeof(loader->error),
                 "module '%.100s' is not a regular file", name);
        return false;
    }
    if ((project && inside(loader->root, resolved)) ||
        (loader->stdlib[0] && inside(loader->stdlib, resolved))) return true;
    snprintf(loader->error, sizeof(loader->error), "module path escapes configured roots");
    return false;
}
static bool resolve_module(Loader *loader, const char *name, size_t length,
                           char resolved[PATH_MAX]) {
    if (!valid_name(name, length)) {
        snprintf(loader->error, sizeof(loader->error),
                 "invalid module name (only ASCII identifiers are allowed)");
        return false;
    }
    char directory[PATH_MAX];
    const char *slash = strrchr(loader->current, '/');
    size_t n = slash ? (size_t)(slash - loader->current) : 1U;
    if (n >= sizeof(directory)) {
        snprintf(loader->error, sizeof(loader->error), "module directory path is too long");
        return false;
    }
    if (slash) { memcpy(directory, loader->current, n); directory[n] = '\0'; }
    else strcpy(directory, ".");
    if (resolve_in(loader, directory, name, length, true, resolved)) return true;
    if (loader->error[0]) return false;
    if (loader->stdlib[0] &&
        resolve_in(loader, loader->stdlib, name, length, false, resolved)) return true;
    if (loader->error[0]) return false;
    snprintf(loader->error, sizeof(loader->error),
             "bytecode-only mode: module '%.100s' has no .sokbc artifact in configured roots",
             name);
    return false;
}
static void loader_destroy(Loader *loader) {
    for (size_t i = 0; i < loader->cache_count; i++) free(loader->cache[i].path);
    for (size_t i = 0; i < loader->loading_count; i++) free(loader->loading[i]);
    free(loader->cache); free(loader->loading);
}
static bool import_module(void *context, SokRuntime *runtime,
                          const char *name, size_t name_length,
                          SokValue importing_environment) {
    Loader *loader = context;
    char path[PATH_MAX];
    if (!resolve_module(loader, name, name_length, path)) return false;
    for (size_t i = 0; i < loader->loading_count; i++) {
        if (strcmp(loader->loading[i], path) == 0) {
            snprintf(loader->error, sizeof(loader->error), "cyclic module import detected");
            return false;
        }
    }
    for (size_t i = 0; i < loader->cache_count; i++) {
        if (strcmp(loader->cache[i].path, path) == 0) {
            SokEnvironmentImportResult imported = sok_environment_import_bindings(
                runtime, importing_environment, loader->cache[i].environment);
            if (imported != SOK_ENVIRONMENT_IMPORT_OK)
                snprintf(loader->error, sizeof(loader->error),
                         imported == SOK_ENVIRONMENT_IMPORT_CONFLICT
                         ? "module export conflicts with an existing local binding"
                         : "cannot import cached module bindings");
            return imported == SOK_ENVIRONMENT_IMPORT_OK;
        }
    }
    if (!grow((void **)&loader->loading, &loader->loading_capacity,
              loader->loading_count + 1U, sizeof(*loader->loading))) {
        snprintf(loader->error, sizeof(loader->error), "out of memory tracking imports");
        return false;
    }
    char *active = strdup(path);
    if (!active) { snprintf(loader->error, sizeof(loader->error), "out of memory"); return false; }
    loader->loading[loader->loading_count++] = active;

    SokValue environment = sok_environment_new(runtime, loader->global);
    if (sok_value_type(environment) != SOK_VALUE_OBJECT || !sok_root_push(runtime, environment)) {
        snprintf(loader->error, sizeof(loader->error), "cannot allocate module environment");
        goto failed;
    }
    if (!sok_list_append(runtime, loader->roots, environment)) {
        (void)sok_root_pop(runtime, 1U);
        snprintf(loader->error, sizeof(loader->error), "cannot retain module environment");
        goto failed;
    }
    (void)sok_root_pop(runtime, 1U);

    size_t length = 0U;
    char *bytes = read_bytes(path, &length);
    if (!bytes) {
        snprintf(loader->error, sizeof(loader->error), "cannot read bytecode module: %s",
                 strerror(errno));
        goto failed;
    }
    SokBytecodeCodecResult decoded = {SOK_BC_CODEC_INVALID_ARGUMENT, 0U};
    SokBytecodeImage *image = sok_bytecode_decode((const uint8_t *)bytes, length, &decoded);
    free(bytes);
    if (!image) {
        snprintf(loader->error, sizeof(loader->error),
                 "invalid bytecode module at byte %zu (codec error %d)",
                 decoded.offset, (int)decoded.code);
        goto failed;
    }
    char previous[PATH_MAX];
    memcpy(previous, loader->current, sizeof(previous));
    snprintf(loader->current, sizeof(loader->current), "%s", path);
    SokVMResult execution = sok_vm_execute_in_environment_with_capabilities(
        runtime, sok_bytecode_image_program(image), environment,
        loader->output, loader->output_context, import_module, loader,
        loader->io_root_fd >= 0 ? &loader->file_capability : NULL);
    memcpy(loader->current, previous, sizeof(previous));
    sok_bytecode_image_release(image);
    if (execution.code != SOK_VM_OK) {
        if (!loader->error[0])
            snprintf(loader->error, sizeof(loader->error),
                     "imported module failed at instruction %zu: %s",
                     execution.instruction_offset, vm_code_name(execution.code));
        goto failed;
    }
    if (!grow((void **)&loader->cache, &loader->cache_capacity,
              loader->cache_count + 1U, sizeof(*loader->cache))) {
        snprintf(loader->error, sizeof(loader->error), "out of memory caching module");
        goto failed;
    }
    char *cached = strdup(path);
    if (!cached) { snprintf(loader->error, sizeof(loader->error), "out of memory"); goto failed; }
    loader->cache[loader->cache_count++] = (CacheEntry){cached, environment};
    SokEnvironmentImportResult imported = sok_environment_import_bindings(
        runtime, importing_environment, environment);
    if (imported != SOK_ENVIRONMENT_IMPORT_OK) {
        loader->cache_count--;
        free(cached);
        snprintf(loader->error, sizeof(loader->error),
                 imported == SOK_ENVIRONMENT_IMPORT_CONFLICT
                 ? "module export conflicts with an existing local binding"
                 : "cannot import module bindings");
        goto failed;
    }
    free(loader->loading[--loader->loading_count]);
    return true;
failed:
    free(loader->loading[--loader->loading_count]);
    return false;
}
static int run_bytecode_file_with_options(
    const char *path, const char *stdlib_path, const char *io_root_path,
    SokVMOutputFn output, SokVMPrepareEnvironmentFn prepare, void *prepare_context,
    SokVMFinishEnvironmentFn finish, void *finish_context) {
    if (!path || !*path) return 64;
    char canonical[PATH_MAX], root[PATH_MAX], canonical_stdlib[PATH_MAX] = "";
    char canonical_io_root[PATH_MAX] = "";
    if (!realpath(path, canonical)) {
        fprintf(stderr, "sok-vm: cannot resolve '%s': %s\n", path, strerror(errno));
        return 66;
    }
    if (stdlib_path) {
        struct stat info;
        if (!realpath(stdlib_path, canonical_stdlib) ||
            stat(canonical_stdlib, &info) != 0 || !S_ISDIR(info.st_mode)) {
            fprintf(stderr, "sok-vm: invalid standard library directory '%s'\n", stdlib_path);
            return 64;
        }
    }
    snprintf(root, sizeof(root), "%s", canonical);
    char *last = strrchr(root, '/');
    if (!last) strcpy(root, ".");
    else if (last == root) last[1] = '\0';
    else *last = '\0';

    if (io_root_path != NULL) {
        struct stat io_info;
        if (!realpath(io_root_path, canonical_io_root) ||
            stat(canonical_io_root, &io_info) != 0 || !S_ISDIR(io_info.st_mode)) {
            fprintf(stderr, "sok-vm: invalid I/O root directory '%s'\n", io_root_path);
            return 64;
        }
    }

    size_t length = 0U;
    char *bytes = read_bytes(canonical, &length);
    if (!bytes) {
        fprintf(stderr, "sok-vm: cannot read '%s': %s\n", canonical, strerror(errno));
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
    Loader loader;
    memset(&loader, 0, sizeof(loader));
    loader.runtime = runtime;
    loader.io_root_fd = -1;
    if (io_root_path != NULL) {
        loader.io_root_fd = open(canonical_io_root, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
        if (loader.io_root_fd < 0) {
            fprintf(stderr, "sok-vm: cannot open I/O root '%s': %s\n", canonical_io_root, strerror(errno));
            loader_destroy(&loader);
            sok_runtime_destroy(runtime);
            sok_bytecode_image_release(image);
            return 66;
        }
        loader.file_capability = (SokVMFileCapability){loader_read_file, loader_write_file, &loader};
    }
    loader.output = output;
    loader.output_context = runtime;
    snprintf(loader.root, sizeof(loader.root), "%s", root);
    snprintf(loader.stdlib, sizeof(loader.stdlib), "%s", canonical_stdlib);
    snprintf(loader.current, sizeof(loader.current), "%s", canonical);
    size_t root_base = sok_root_depth(runtime);
    int status = 0;
    loader.global = sok_environment_new(runtime, sok_null());
    if (sok_value_type(loader.global) != SOK_VALUE_OBJECT ||
        !sok_root_push(runtime, loader.global)) {
        fputs("sok-vm: cannot initialize global environment\n", stderr);
        status = 70;
    } else {
        loader.roots = sok_list_new(runtime);
        if (sok_value_type(loader.roots) != SOK_VALUE_OBJECT ||
            !sok_root_push(runtime, loader.roots)) {
            fputs("sok-vm: cannot initialize module roots\n", stderr);
            status = 70;
        } else if (prepare != NULL &&
                   !prepare(runtime, loader.global, prepare_context)) {
            fputs("sok-vm: failed to initialize root environment\n", stderr);
            status = 70;
        } else {
            SokVMResult result = sok_vm_execute_in_environment_with_capabilities(
                runtime, sok_bytecode_image_program(image), loader.global,
                output, runtime, import_module, &loader,
                loader.io_root_fd >= 0 ? &loader.file_capability : NULL);
            if (result.code == SOK_VM_OK && finish != NULL &&
                !finish(runtime, loader.global, finish_context)) {
                fputs("sok-vm: result callback failed\n", stderr);
                status = 70;
            }
            if (result.code != SOK_VM_OK) {
                if (loader.error[0])
                    fprintf(stderr, "sok-vm: import error: %s\n", loader.error);
                else
                    fprintf(stderr, "sok-vm: runtime error at instruction %zu (code %d)\n",
                            result.instruction_offset, (int)result.code);
                status = 70;
            }
        }
    }
    (void)sok_root_pop(runtime, sok_root_depth(runtime) - root_base);
    (void)sok_gc_collect(runtime);
    loader_destroy(&loader);
    if (loader.io_root_fd >= 0) (void)close(loader.io_root_fd);
    sok_runtime_destroy(runtime);
    sok_bytecode_image_release(image);
    return status;
}


int sok_vm_run_bytecode_file_with_callbacks(
    const char *path, const char *stdlib_path, SokVMOutputFn output,
    SokVMPrepareEnvironmentFn prepare, void *prepare_context,
    SokVMFinishEnvironmentFn finish, void *finish_context) {
    return run_bytecode_file_with_options(path, stdlib_path, NULL, output,
        prepare, prepare_context, finish, finish_context);
}

int sok_vm_run_bytecode_file_with_io_root(const char *path, const char *stdlib_path,
                                          const char *io_root_path,
                                          SokVMOutputFn output) {
    return run_bytecode_file_with_options(path, stdlib_path, io_root_path,
        output, NULL, NULL, NULL, NULL);
}

int sok_vm_run_bytecode_file_with_environment(
    const char *path, const char *stdlib_path, SokVMOutputFn output,
    SokVMPrepareEnvironmentFn prepare, void *prepare_context) {
    return sok_vm_run_bytecode_file_with_callbacks(
        path, stdlib_path, output, prepare, prepare_context, NULL, NULL);
}

int sok_vm_run_bytecode_file(const char *path, const char *stdlib_path,
                             SokVMOutputFn output) {
    return sok_vm_run_bytecode_file_with_callbacks(
        path, stdlib_path, output, NULL, NULL, NULL, NULL);
}


bool sok_vm_bind_source_environment(SokRuntime *runtime, SokValue environment,
                                    void *context) {
    const SokVMSourceEnvironment *source =
        (const SokVMSourceEnvironment *)context;
    if (runtime == NULL || source == NULL ||
        (source->source == NULL && source->source_length != 0U)) return false;

    size_t root_base = sok_root_depth(runtime);
    bool ok = false;
    SokValue source_value = sok_string(runtime, source->source ? source->source : "",
                                       source->source_length);
    if (sok_value_type(source_value) != SOK_VALUE_OBJECT ||
        !sok_root_push(runtime, source_value)) goto cleanup;

    SokValue source_name = sok_string(runtime, "source_text", 11U);
    if (sok_value_type(source_name) != SOK_VALUE_OBJECT ||
        !sok_root_push(runtime, source_name) ||
        !sok_environment_define(runtime, environment, source_name, source_value))
        goto cleanup;

    SokValue lines = sok_list_new(runtime);
    if (sok_value_type(lines) != SOK_VALUE_OBJECT || !sok_root_push(runtime, lines))
        goto cleanup;

    size_t start = 0U;
    for (size_t i = 0U; i <= source->source_length; i++) {
        if (i != source->source_length && source->source[i] != '\n') continue;
        size_t end = i;
        if (end > start && source->source[end - 1U] == '\r') end--;
        SokValue line = sok_string(runtime,
            source->source ? source->source + start : "", end - start);
        if (sok_value_type(line) != SOK_VALUE_OBJECT || !sok_root_push(runtime, line))
            goto cleanup;
        bool appended = sok_list_append(runtime, lines, line);
        (void)sok_root_pop(runtime, 1U);
        if (!appended) goto cleanup;
        start = i + 1U;
    }

    SokValue lines_name = sok_string(runtime, "source_lines", 12U);
    if (sok_value_type(lines_name) != SOK_VALUE_OBJECT ||
        !sok_root_push(runtime, lines_name) ||
        !sok_environment_define(runtime, environment, lines_name, lines))
        goto cleanup;
    ok = true;

cleanup:
    (void)sok_root_pop(runtime, sok_root_depth(runtime) - root_base);
    return ok;
}
