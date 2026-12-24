#define _POSIX_C_SOURCE 200809L

#include "sok_byte_io.h"

#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

static SokByteIOCode map_errno(int error) {
    if (error == ENOENT || error == ENOTDIR) return SOK_BYTE_IO_NOT_FOUND;
    if (error == EACCES || error == EPERM || error == EROFS)
        return SOK_BYTE_IO_PERMISSION_DENIED;
    if (error == ENOSYS || error == ENOTSUP || error == EOPNOTSUPP)
        return SOK_BYTE_IO_UNSUPPORTED_OPERATION;
    return SOK_BYTE_IO_IO_ERROR;
}

SokByteIOCode sok_byte_io_read_file(const char *path, size_t max_size,
                                    SokByteBuffer **out) {
    if (out == NULL) return SOK_BYTE_IO_INVALID_ARGUMENT;
    *out = NULL;
    if (path == NULL || path[0] == '\0' ||
        max_size > SOK_BYTE_BUFFER_MAX_SIZE)
        return SOK_BYTE_IO_INVALID_ARGUMENT;

    int fd = open(path, O_RDONLY);
    if (fd < 0) return map_errno(errno);

    struct stat info;
    if (fstat(fd, &info) != 0) {
        int error = errno;
        (void)close(fd);
        return map_errno(error);
    }
    if (!S_ISREG(info.st_mode)) {
        (void)close(fd);
        return SOK_BYTE_IO_INVALID_ARGUMENT;
    }
    if (info.st_size < 0 || (uintmax_t)info.st_size > (uintmax_t)max_size) {
        (void)close(fd);
        return SOK_BYTE_IO_RESOURCE_LIMIT;
    }

    SokByteBuffer *buffer = NULL;
    SokByteBufferCode created = sok_byte_buffer_new(&buffer);
    if (created != SOK_BYTE_BUFFER_OK) {
        (void)close(fd);
        return created == SOK_BYTE_BUFFER_ALLOCATION_FAILURE
            ? SOK_BYTE_IO_ALLOCATION_FAILURE : SOK_BYTE_IO_IO_ERROR;
    }

    uint8_t chunk[4096];
    SokByteIOCode result = SOK_BYTE_IO_OK;
    for (;;) {
        ssize_t count = read(fd, chunk, sizeof(chunk));
        if (count < 0) {
            if (errno == EINTR) continue;
            result = map_errno(errno);
            break;
        }
        if (count == 0) break;
        size_t current = 0U;
        if (sok_byte_buffer_length(buffer, &current) != SOK_BYTE_BUFFER_OK) {
            result = SOK_BYTE_IO_IO_ERROR;
            break;
        }
        if ((size_t)count > max_size - current) {
            result = SOK_BYTE_IO_RESOURCE_LIMIT;
            break;
        }
        for (ssize_t i = 0; i < count; i++) {
            SokByteBufferCode appended =
                sok_byte_buffer_append(buffer, (uint32_t)chunk[i]);
            if (appended != SOK_BYTE_BUFFER_OK) {
                result = appended == SOK_BYTE_BUFFER_ALLOCATION_FAILURE
                    ? SOK_BYTE_IO_ALLOCATION_FAILURE
                    : SOK_BYTE_IO_RESOURCE_LIMIT;
                break;
            }
        }
        if (result != SOK_BYTE_IO_OK) break;
    }

    if (close(fd) != 0 && result == SOK_BYTE_IO_OK)
        result = map_errno(errno);
    if (result != SOK_BYTE_IO_OK) {
        sok_byte_buffer_release(buffer);
        return result;
    }
    *out = buffer;
    return SOK_BYTE_IO_OK;
}

SokByteIOCode sok_byte_io_write_file_atomic(const char *path,
                                            const SokByteBuffer *buffer) {
    if (path == NULL || path[0] == '\0' || buffer == NULL)
        return SOK_BYTE_IO_INVALID_ARGUMENT;

    size_t length = 0U;
    if (sok_byte_buffer_length(buffer, &length) != SOK_BYTE_BUFFER_OK)
        return SOK_BYTE_IO_INVALID_ARGUMENT;
    if (length > SOK_BYTE_BUFFER_MAX_SIZE)
        return SOK_BYTE_IO_RESOURCE_LIMIT;
    size_t path_length = strlen(path);
    static const char suffix[] = ".sok-tmp-XXXXXX";
    if (path_length > SIZE_MAX - sizeof(suffix))
        return SOK_BYTE_IO_RESOURCE_LIMIT;
    char *temporary = (char *)malloc(path_length + sizeof(suffix));
    if (temporary == NULL) return SOK_BYTE_IO_ALLOCATION_FAILURE;
    memcpy(temporary, path, path_length);
    memcpy(temporary + path_length, suffix, sizeof(suffix));

    int fd = mkstemp(temporary);
    if (fd < 0) {
        SokByteIOCode result = map_errno(errno);
        free(temporary);
        return result;
    }

    SokByteIOCode result = SOK_BYTE_IO_OK;
    uint8_t chunk[4096];
    size_t offset = 0U;
    while (offset < length) {
        size_t amount = length - offset;
        if (amount > sizeof(chunk)) amount = sizeof(chunk);
        for (size_t i = 0U; i < amount; i++) {
            if (sok_byte_buffer_get(buffer, offset + i, &chunk[i]) !=
                SOK_BYTE_BUFFER_OK) {
                result = SOK_BYTE_IO_INVALID_ARGUMENT;
                break;
            }
        }
        if (result != SOK_BYTE_IO_OK) break;
        size_t written = 0U;
        while (written < amount) {
            ssize_t count = write(fd, chunk + written, amount - written);
            if (count < 0) {
                if (errno == EINTR) continue;
                result = map_errno(errno);
                break;
            }
            if (count == 0) {
                result = SOK_BYTE_IO_IO_ERROR;
                break;
            }
            written += (size_t)count;
        }
        if (result != SOK_BYTE_IO_OK) break;
        offset += amount;
    }

    if (close(fd) != 0 && result == SOK_BYTE_IO_OK)
        result = map_errno(errno);
    if (result == SOK_BYTE_IO_OK && rename(temporary, path) != 0)
        result = map_errno(errno);
    if (result != SOK_BYTE_IO_OK) (void)unlink(temporary);
    free(temporary);
    return result;
}


#define SOK_BYTE_IO_MAX_PATH 4096U

static atomic_ulong temporary_sequence = ATOMIC_VAR_INIT(1UL);

static bool valid_relative_path(const char *path, size_t length) {
    if (path == NULL || length == 0U || length > SOK_BYTE_IO_MAX_PATH ||
        path[0] == '/' || memchr(path, '\\0', length) != NULL ||
        memchr(path, '\\\\', length) != NULL)
        return false;
    size_t component_start = 0U;
    for (size_t i = 0U; i <= length; i++) {
        if (i != length && path[i] != '/') continue;
        size_t component_length = i - component_start;
        if (component_length == 0U ||
            (component_length == 1U && path[component_start] == '.') ||
            (component_length == 2U && path[component_start] == '.' &&
             path[component_start + 1U] == '.'))
            return false;
        component_start = i + 1U;
    }
    return true;
}

/* Resolve only parent directories. Each component is opened relative to the
 * previous descriptor with O_NOFOLLOW, preventing symlink traversal and
 * avoiding string-prefix checks. copy is returned for the basename lifetime. */
static SokByteIOCode open_parent_at(int root_fd, const char *path,
                                    size_t path_length, int *parent_out,
                                    char **copy_out, char **base_out) {
    if (parent_out == NULL || copy_out == NULL || base_out == NULL ||
        !valid_relative_path(path, path_length))
        return SOK_BYTE_IO_INVALID_ARGUMENT;
    *parent_out = -1;
    *copy_out = NULL;
    *base_out = NULL;
    struct stat root_info;
    if (fstat(root_fd, &root_info) != 0) return map_errno(errno);
    if (!S_ISDIR(root_info.st_mode)) return SOK_BYTE_IO_INVALID_ARGUMENT;

    char *copy = (char *)malloc(path_length + 1U);
    if (copy == NULL) return SOK_BYTE_IO_ALLOCATION_FAILURE;
    memcpy(copy, path, path_length);
    copy[path_length] = '\\0';

    int current = dup(root_fd);
    if (current < 0) {
        SokByteIOCode result = map_errno(errno);
        free(copy);
        return result;
    }
    (void)fcntl(current, F_SETFD, FD_CLOEXEC);

    char *component = copy;
    for (;;) {
        char *slash = strchr(component, '/');
        if (slash == NULL) {
            *parent_out = current;
            *copy_out = copy;
            *base_out = component;
            return SOK_BYTE_IO_OK;
        }
        *slash = '\\0';
        int next = openat(current, component,
                          O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
        if (next < 0) {
            SokByteIOCode result = map_errno(errno);
            (void)close(current);
            free(copy);
            return result;
        }
        (void)close(current);
        current = next;
        component = slash + 1;
    }
}

SokByteIOCode sok_byte_io_read_file_at(int root_fd, const char *relative_path,
                                       size_t path_length, size_t max_size,
                                       SokByteBuffer **out) {
    if (out == NULL) return SOK_BYTE_IO_INVALID_ARGUMENT;
    *out = NULL;
    if (max_size > SOK_BYTE_BUFFER_MAX_SIZE)
        return SOK_BYTE_IO_INVALID_ARGUMENT;
    int parent = -1;
    char *copy = NULL, *base = NULL;
    SokByteIOCode result = open_parent_at(root_fd, relative_path, path_length,
                                          &parent, &copy, &base);
    if (result != SOK_BYTE_IO_OK) return result;

    int fd = openat(parent, base, O_RDONLY | O_NOFOLLOW | O_CLOEXEC);
    if (fd < 0) {
        result = map_errno(errno);
        (void)close(parent);
        free(copy);
        return result;
    }
    struct stat info;
    if (fstat(fd, &info) != 0) result = map_errno(errno);
    else if (!S_ISREG(info.st_mode)) result = SOK_BYTE_IO_INVALID_ARGUMENT;
    else if (info.st_size < 0 ||
             (uintmax_t)info.st_size > (uintmax_t)max_size)
        result = SOK_BYTE_IO_RESOURCE_LIMIT;

    SokByteBuffer *buffer = NULL;
    if (result == SOK_BYTE_IO_OK) {
        SokByteBufferCode created = sok_byte_buffer_new(&buffer);
        if (created != SOK_BYTE_BUFFER_OK)
            result = created == SOK_BYTE_BUFFER_ALLOCATION_FAILURE
                ? SOK_BYTE_IO_ALLOCATION_FAILURE : SOK_BYTE_IO_IO_ERROR;
    }

    uint8_t chunk[4096];
    while (result == SOK_BYTE_IO_OK) {
        ssize_t count = read(fd, chunk, sizeof(chunk));
        if (count < 0) {
            if (errno == EINTR) continue;
            result = map_errno(errno);
            break;
        }
        if (count == 0) break;
        size_t current_length = 0U;
        if (sok_byte_buffer_length(buffer, &current_length) != SOK_BYTE_BUFFER_OK) {
            result = SOK_BYTE_IO_IO_ERROR;
            break;
        }
        if ((size_t)count > max_size - current_length) {
            result = SOK_BYTE_IO_RESOURCE_LIMIT;
            break;
        }
        for (ssize_t i = 0; i < count; i++) {
            SokByteBufferCode appended =
                sok_byte_buffer_append(buffer, (uint32_t)chunk[i]);
            if (appended != SOK_BYTE_BUFFER_OK) {
                result = appended == SOK_BYTE_BUFFER_ALLOCATION_FAILURE
                    ? SOK_BYTE_IO_ALLOCATION_FAILURE : SOK_BYTE_IO_RESOURCE_LIMIT;
                break;
            }
        }
    }
    if (close(fd) != 0 && result == SOK_BYTE_IO_OK)
        result = map_errno(errno);
    (void)close(parent);
    free(copy);
    if (result != SOK_BYTE_IO_OK) {
        sok_byte_buffer_release(buffer);
        return result;
    }
    *out = buffer;
    return SOK_BYTE_IO_OK;
}

SokByteIOCode sok_byte_io_write_file_atomic_at(
    int root_fd, const char *relative_path, size_t path_length,
    const SokByteBuffer *buffer) {
    if (buffer == NULL) return SOK_BYTE_IO_INVALID_ARGUMENT;
    size_t length = 0U;
    if (sok_byte_buffer_length(buffer, &length) != SOK_BYTE_BUFFER_OK)
        return SOK_BYTE_IO_INVALID_ARGUMENT;
    if (length > SOK_BYTE_BUFFER_MAX_SIZE)
        return SOK_BYTE_IO_RESOURCE_LIMIT;

    int parent = -1;
    char *copy = NULL, *base = NULL;
    SokByteIOCode result = open_parent_at(root_fd, relative_path, path_length,
                                          &parent, &copy, &base);
    if (result != SOK_BYTE_IO_OK) return result;

    struct stat existing;
    if (fstatat(parent, base, &existing, AT_SYMLINK_NOFOLLOW) == 0) {
        if (!S_ISREG(existing.st_mode)) result = SOK_BYTE_IO_INVALID_ARGUMENT;
    } else if (errno != ENOENT) {
        result = map_errno(errno);
    }

    char temporary[96];
    int fd = -1;
    for (unsigned attempt = 0U;
         result == SOK_BYTE_IO_OK && attempt < 128U; attempt++) {
        unsigned long sequence = atomic_fetch_add(&temporary_sequence, 1UL);
        int written = snprintf(temporary, sizeof(temporary),
                               ".sok-tmp-%ld-%lu", (long)getpid(), sequence);
        if (written < 0 || (size_t)written >= sizeof(temporary)) {
            result = SOK_BYTE_IO_IO_ERROR;
            break;
        }
        fd = openat(parent, temporary,
                    O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC,
                    0600);
        if (fd >= 0) break;
        if (errno != EEXIST) {
            result = map_errno(errno);
            break;
        }
    }
    if (result == SOK_BYTE_IO_OK && fd < 0)
        result = SOK_BYTE_IO_IO_ERROR;

    uint8_t chunk[4096];
    size_t offset = 0U;
    while (result == SOK_BYTE_IO_OK && offset < length) {
        size_t amount = length - offset;
        if (amount > sizeof(chunk)) amount = sizeof(chunk);
        for (size_t i = 0U; i < amount; i++) {
            if (sok_byte_buffer_get(buffer, offset + i, &chunk[i]) !=
                SOK_BYTE_BUFFER_OK) {
                result = SOK_BYTE_IO_INVALID_ARGUMENT;
                break;
            }
        }
        size_t written = 0U;
        while (result == SOK_BYTE_IO_OK && written < amount) {
            ssize_t count = write(fd, chunk + written, amount - written);
            if (count < 0) {
                if (errno == EINTR) continue;
                result = map_errno(errno);
                break;
            }
            if (count == 0) {
                result = SOK_BYTE_IO_IO_ERROR;
                break;
            }
            written += (size_t)count;
        }
        if (result == SOK_BYTE_IO_OK) offset += amount;
    }

    if (fd >= 0 && close(fd) != 0 && result == SOK_BYTE_IO_OK)
        result = map_errno(errno);
    if (result == SOK_BYTE_IO_OK && renameat(parent, temporary, parent, base) != 0)
        result = map_errno(errno);
    if (result != SOK_BYTE_IO_OK && fd >= 0)
        (void)unlinkat(parent, temporary, 0);
    (void)close(parent);
    free(copy);
    return result;
}
