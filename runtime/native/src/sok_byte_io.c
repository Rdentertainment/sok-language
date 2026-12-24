#define _POSIX_C_SOURCE 200809L

#include "sok_byte_io.h"

#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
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
