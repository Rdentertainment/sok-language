#ifndef SOK_BYTE_IO_H
#define SOK_BYTE_IO_H

#include "sok_byte_buffer.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    SOK_BYTE_IO_OK = 0,
    SOK_BYTE_IO_INVALID_ARGUMENT,
    SOK_BYTE_IO_RESOURCE_LIMIT,
    SOK_BYTE_IO_ALLOCATION_FAILURE,
    SOK_BYTE_IO_NOT_FOUND,
    SOK_BYTE_IO_PERMISSION_DENIED,
    SOK_BYTE_IO_IO_ERROR,
    SOK_BYTE_IO_UNSUPPORTED_OPERATION
} SokByteIOCode;

/* Reads a regular file as raw bytes; max_size must not exceed 64 MiB. */
SokByteIOCode sok_byte_io_read_file(const char *path, size_t max_size,
                                    SokByteBuffer **out);
/* Atomically replaces path with the exact bytes in buffer. */
SokByteIOCode sok_byte_io_write_file_atomic(const char *path,
                                            const SokByteBuffer *buffer);

/* Root-confined variants. root_fd is an open directory descriptor owned by
 * the caller. Paths are relative UTF-8 byte strings; no symlink component is
 * followed. The caller retains ownership of root_fd. */
SokByteIOCode sok_byte_io_read_file_at(int root_fd, const char *relative_path,
                                       size_t path_length, size_t max_size,
                                       SokByteBuffer **out);
SokByteIOCode sok_byte_io_write_file_atomic_at(
    int root_fd, const char *relative_path, size_t path_length,
    const SokByteBuffer *buffer);

#ifdef __cplusplus
}
#endif

#endif
