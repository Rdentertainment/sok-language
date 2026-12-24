#define _POSIX_C_SOURCE 200809L

#include "sok_byte_io.h"

#include <assert.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static void append_bytes(SokByteBuffer *buffer, const uint8_t *bytes,
                         size_t length) {
    for (size_t i = 0U; i < length; i++)
        assert(sok_byte_buffer_append(buffer, bytes[i]) == SOK_BYTE_BUFFER_OK);
}

static void assert_file_bytes(const char *path, const uint8_t *expected,
                              size_t expected_length) {
    int fd = open(path, O_RDONLY);
    assert(fd >= 0);
    uint8_t actual[64];
    assert(expected_length <= sizeof(actual));
    ssize_t count = read(fd, actual, sizeof(actual));
    assert(count == (ssize_t)expected_length);
    assert(memcmp(actual, expected, expected_length) == 0);
    assert(close(fd) == 0);
}

int main(void) {
    char directory[] = "/tmp/sok-byte-io-XXXXXX";
    assert(mkdtemp(directory) != NULL);
    char path[256], missing[256], directory_target[256], oversized[256];
    assert(snprintf(path, sizeof(path), "%s/data.bin", directory) > 0);
    assert(snprintf(missing, sizeof(missing), "%s/missing.bin", directory) > 0);
    assert(snprintf(directory_target, sizeof(directory_target), "%s/target-dir", directory) > 0);
    assert(snprintf(oversized, sizeof(oversized), "%s/oversized.bin", directory) > 0);

    static const uint8_t payload[] = {0U, 1U, 127U, 128U, 254U, 255U, 0xC3U, 0x28U};
    SokByteBuffer *buffer = NULL;
    assert(sok_byte_buffer_new(&buffer) == SOK_BYTE_BUFFER_OK);
    append_bytes(buffer, payload, sizeof(payload));

    /* Exact binary round-trip and replacement of an existing destination. */
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    assert(fd >= 0);
    assert(write(fd, "old", 3U) == 3);
    assert(close(fd) == 0);
    assert(sok_byte_io_write_file_atomic(path, buffer) == SOK_BYTE_IO_OK);
    assert_file_bytes(path, payload, sizeof(payload));

    SokByteBuffer *loaded = NULL;
    assert(sok_byte_io_read_file(path, SOK_BYTE_BUFFER_MAX_SIZE, &loaded) ==
           SOK_BYTE_IO_OK);
    size_t length = 0U;
    assert(sok_byte_buffer_length(loaded, &length) == SOK_BYTE_BUFFER_OK);
    assert(length == sizeof(payload));
    for (size_t i = 0U; i < length; i++) {
        uint8_t value = 0U;
        assert(sok_byte_buffer_get(loaded, i, &value) == SOK_BYTE_BUFFER_OK);
        assert(value == payload[i]);
    }

    /* A caller limit is enforced and does not expose a partial result. */
    SokByteBuffer *rejected = NULL;
    assert(sok_byte_io_read_file(path, sizeof(payload) - 1U, &rejected) ==
           SOK_BYTE_IO_RESOURCE_LIMIT);
    assert(rejected == NULL);
    assert(sok_byte_io_read_file(missing, 1024U, &rejected) ==
           SOK_BYTE_IO_NOT_FOUND);
    assert(rejected == NULL);
    assert(sok_byte_io_read_file(path, SOK_BYTE_BUFFER_MAX_SIZE + 1U, &rejected) ==
           SOK_BYTE_IO_INVALID_ARGUMENT);

    /* Atomic replacement failure leaves an existing directory untouched. */
    assert(mkdir(directory_target, 0700) == 0);
    assert(sok_byte_io_write_file_atomic(directory_target, buffer) ==
           SOK_BYTE_IO_IO_ERROR);
    struct stat info;
    assert(stat(directory_target, &info) == 0);
    assert(S_ISDIR(info.st_mode));

    /* A sparse file above the hard limit is rejected before allocation. */
    fd = open(oversized, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    assert(fd >= 0);
    assert(ftruncate(fd, (off_t)SOK_BYTE_BUFFER_MAX_SIZE + 1) == 0);
    assert(close(fd) == 0);
    assert(sok_byte_io_read_file(oversized, SOK_BYTE_BUFFER_MAX_SIZE, &rejected) ==
           SOK_BYTE_IO_RESOURCE_LIMIT);
    assert(rejected == NULL);

    /* Root-confined operations never follow symlinks or accept traversal. */
    char nested_dir[256], nested_file[256], linked_file[256];
    assert(snprintf(nested_dir, sizeof(nested_dir), "%s/sub", directory) > 0);
    assert(snprintf(nested_file, sizeof(nested_file), "%s/data.bin", nested_dir) > 0);
    assert(snprintf(linked_file, sizeof(linked_file), "%s/linked.bin", directory) > 0);
    assert(mkdir(nested_dir, 0700) == 0);
    int root_fd = open(directory, O_RDONLY | O_DIRECTORY);
    assert(root_fd >= 0);
    assert(sok_byte_io_write_file_atomic_at(root_fd, "sub/data.bin", 12U,
                                             buffer) == SOK_BYTE_IO_OK);
    assert_file_bytes(nested_file, payload, sizeof(payload));

    SokByteBuffer *confined = NULL;
    assert(sok_byte_io_read_file_at(root_fd, "sub/data.bin", 12U,
                                    SOK_BYTE_BUFFER_MAX_SIZE, &confined) ==
           SOK_BYTE_IO_OK);
    assert(sok_byte_buffer_length(confined, &length) == SOK_BYTE_BUFFER_OK);
    assert(length == sizeof(payload));
    for (size_t i = 0U; i < length; i++) {
        uint8_t value = 0U;
        assert(sok_byte_buffer_get(confined, i, &value) == SOK_BYTE_BUFFER_OK);
        assert(value == payload[i]);
    }
    sok_byte_buffer_release(confined);
    confined = NULL;

    assert(sok_byte_io_read_file_at(root_fd, "../data.bin", 11U, 1024U,
                                    &confined) == SOK_BYTE_IO_INVALID_ARGUMENT);
    assert(confined == NULL);
    assert(sok_byte_io_read_file_at(root_fd, "/etc/passwd", 11U, 1024U,
                                    &confined) == SOK_BYTE_IO_INVALID_ARGUMENT);
    assert(confined == NULL);
    assert(sok_byte_io_read_file_at(root_fd, "sub//data.bin", 13U, 1024U,
                                    &confined) == SOK_BYTE_IO_INVALID_ARGUMENT);
    assert(confined == NULL);
    assert(symlink(path, linked_file) == 0);
    assert(sok_byte_io_read_file_at(root_fd, "linked.bin", 10U, 1024U,
                                    &confined) != SOK_BYTE_IO_OK);
    assert(confined == NULL);
    assert(sok_byte_io_write_file_atomic_at(root_fd, "linked.bin", 10U,
                                             buffer) == SOK_BYTE_IO_INVALID_ARGUMENT);
    assert(sok_byte_io_read_file_at(root_fd, "sub/../data.bin", 15U, 1024U,
                                    &confined) == SOK_BYTE_IO_INVALID_ARGUMENT);
    assert(confined == NULL);
    assert(close(root_fd) == 0);
    assert(unlink(linked_file) == 0);
    assert(unlink(nested_file) == 0);
    assert(rmdir(nested_dir) == 0);

    sok_byte_buffer_release(loaded);
    sok_byte_buffer_release(buffer);
    assert(unlink(path) == 0);
    assert(unlink(oversized) == 0);
    assert(rmdir(directory_target) == 0);
    assert(rmdir(directory) == 0);
    return 0;
}
