#include "vfs/vfs_backend_os.h"
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#if defined(_WIN32)
#include <direct.h>
#endif
#include "core/core_defs.h"
#include "memory/memory_defs.h"
#include "vfs/vfs_defs.h"
#include "vfs/vfs_path.h"

struct VfsBackendOs {
    Allocator *allocator;
    char root_dir[VFS_MAX_OS_PATH_BYTES];
    size_t root_len;
    bool is_read_only;
};

typedef struct VfsOsStreamState {
    Allocator *stream_allocator;
    FILE *file_handle;
    size_t total_size;
} VfsOsStreamState;

static EngineResult resolve_os_path(
    const VfsBackendOs *os_b, StringView rel_path, char *out_full, size_t full_cap, size_t *out_full_len)
{
    char norm[VFS_MAX_RELATIVE_PATH_BYTES] = {0};
    size_t norm_len = SIZE_ZERO;
    EngineResult status = (os_b != NULL) ? vfs_path_normalize_relative(rel_path, norm, sizeof(norm), &norm_len)
                                         : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    return vfs_path_join_os(
        string_view_from_parts(os_b->root_dir, os_b->root_len),
        string_view_from_parts(norm, norm_len),
        out_full, full_cap, out_full_len);
}

static EngineResult stat_os_regular_file(
    const VfsBackendOs *os_b, StringView rel_path, char *out_full, size_t full_cap, struct stat *out_st)
{
    size_t full_len = SIZE_ZERO;
    EngineResult status = resolve_os_path(os_b, rel_path, out_full, full_cap, &full_len);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    return (stat(out_full, out_st) == VFS_OS_CALL_OK && (out_st->st_mode & S_IFDIR) == VFS_OS_CALL_OK)
               ? ENGINE_RESULT_OK
               : ENGINE_RESULT_ERR_NOT_FOUND;
}

static EngineResult open_os_regular_file(
    const VfsBackendOs *os_b, StringView rel_path, FILE **out_fp, size_t *out_fsize)
{
    char full_path[VFS_MAX_OS_PATH_BYTES] = {0};
    struct stat st = {0};
    FILE *fp = NULL;
    long raw_size = VFS_OS_NEGATIVE_FTEL;
    EngineResult status = stat_os_regular_file(os_b, rel_path, full_path, sizeof(full_path), &st);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    fp = fopen(full_path, VFS_OS_MODE_READ_BINARY);
    if (fp == NULL) {
        return ENGINE_RESULT_ERR_VFS_IO_FAILURE;
    }
    if (fseek(fp, (long)I32_ZERO, VFS_OS_SEEK_END_ORIGIN) != VFS_OS_CALL_OK ||
        (raw_size = ftell(fp)) < (long)I32_ZERO ||
        fseek(fp, (long)I32_ZERO, VFS_OS_SEEK_SET_ORIGIN) != VFS_OS_CALL_OK) {
        (void)fclose(fp);
        return ENGINE_RESULT_ERR_VFS_IO_FAILURE;
    }
    *out_fp = fp;
    *out_fsize = (size_t)raw_size;
    return ENGINE_RESULT_OK;
}

static void ensure_os_parent_dirs(const char *full_path, size_t full_len, size_t root_len)
{
    char dir_buf[VFS_MAX_OS_PATH_BYTES] = {0};
    size_t pos = INDEX_FIRST;
    if (full_len >= sizeof(dir_buf)) {
        return;
    }
    memcpy(dir_buf, full_path, full_len + SIZE_ONE);
    for (pos = root_len; pos < full_len; pos += INDEX_STEP) {
        if (dir_buf[pos] == VFS_CHAR_SLASH || dir_buf[pos] == VFS_CHAR_BACKSLASH) {
            char saved = dir_buf[pos];
            dir_buf[pos] = CHAR_NULL_TERMINATOR;
#if defined(_WIN32)
            (void)_mkdir(dir_buf);
#else
            (void)mkdir(dir_buf, VFS_OS_POSIX_DIR_MODE);
#endif
            dir_buf[pos] = saved;
        }
    }
}

static EngineResult os_stream_read(void *state_ptr, void *out_buf, size_t req_bytes, size_t *out_read)
{
    VfsOsStreamState *st = (VfsOsStreamState *)state_ptr;
    if (st == NULL || st->file_handle == NULL) {
        return ENGINE_RESULT_ERR_VFS_IO_FAILURE;
    }
    *out_read = fread(out_buf, SIZE_ONE, req_bytes, st->file_handle);
    return (ferror(st->file_handle) == VFS_OS_CALL_OK) ? ENGINE_RESULT_OK : ENGINE_RESULT_ERR_VFS_IO_FAILURE;
}

static EngineResult os_stream_seek(void *state_ptr, size_t byte_offset)
{
    VfsOsStreamState *st = (VfsOsStreamState *)state_ptr;
    if (st == NULL || st->file_handle == NULL || byte_offset > st->total_size) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return (fseek(st->file_handle, (long)byte_offset, VFS_OS_SEEK_SET_ORIGIN) == VFS_OS_CALL_OK)
               ? ENGINE_RESULT_OK
               : ENGINE_RESULT_ERR_VFS_IO_FAILURE;
}

static EngineResult os_stream_close(void *state_ptr)
{
    VfsOsStreamState *st = (VfsOsStreamState *)state_ptr;
    int close_rc = VFS_OS_CALL_OK;
    EngineResult free_st = ENGINE_RESULT_OK;
    if (st == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (st->file_handle != NULL) {
        close_rc = fclose(st->file_handle);
    }
    free_st = allocator_free(st->stream_allocator, st, sizeof(VfsOsStreamState));
    return (close_rc == VFS_OS_CALL_OK) ? free_st : ENGINE_RESULT_ERR_VFS_IO_FAILURE;
}

static const VfsStreamVTable k_os_stream_vtable = {os_stream_read, os_stream_seek, os_stream_close};

static EngineResult os_stat_entry(void *backend_state, StringView rel_path, VfsEntryStat *out_stat)
{
    VfsBackendOs *os_b = (VfsBackendOs *)backend_state;
    char full_path[VFS_MAX_OS_PATH_BYTES] = {0};
    struct stat st = {0};
    EngineResult status = stat_os_regular_file(os_b, rel_path, full_path, sizeof(full_path), &st);
    if (status == ENGINE_RESULT_OK) {
        out_stat->exists = true;
        out_stat->is_writable = !os_b->is_read_only;
        out_stat->size_bytes = (st.st_size > I64_ZERO) ? (size_t)st.st_size : SIZE_ZERO;
        out_stat->modified_timestamp_ticks = (st.st_mtime > I64_ZERO) ? (uint64_t)st.st_mtime : U64_ZERO;
    }
    return status;
}

static EngineResult os_read_entire_file(
    void *backend_state, StringView rel_path, Allocator *out_alloc, uint8_t **out_bytes, size_t *out_size)
{
    FILE *fp = NULL;
    size_t fsize = SIZE_ZERO;
    uint8_t *buf = NULL;
    EngineResult status = open_os_regular_file((VfsBackendOs *)backend_state, rel_path, &fp, &fsize);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    if (fsize > SIZE_ZERO) {
        status = allocator_alloc(out_alloc, fsize, MEMORY_MIN_ALIGNMENT_BYTES, (void **)&buf);
        if (status == ENGINE_RESULT_OK && fread(buf, SIZE_ONE, fsize, fp) != fsize) {
            EngineResult free_st = allocator_free(out_alloc, buf, fsize);
            (void)free_st;
            buf = NULL;
            status = ENGINE_RESULT_ERR_VFS_IO_FAILURE;
        }
    }
    (void)fclose(fp);
    if (status == ENGINE_RESULT_OK) {
        *out_bytes = buf;
        *out_size = fsize;
    }
    return status;
}

static EngineResult os_open_stream(
    void *backend_state, StringView rel_path, Allocator *stream_alloc, VfsReadStream *out_stream)
{
    FILE *fp = NULL;
    size_t fsize = SIZE_ZERO;
    VfsOsStreamState *stream_st = NULL;
    EngineResult status = open_os_regular_file((VfsBackendOs *)backend_state, rel_path, &fp, &fsize);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    status = allocator_alloc_zeroed(stream_alloc, sizeof(VfsOsStreamState), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&stream_st);
    if (status != ENGINE_RESULT_OK) {
        (void)fclose(fp);
        return status;
    }
    stream_st->stream_allocator = stream_alloc;
    stream_st->file_handle = fp;
    stream_st->total_size = fsize;
    out_stream->vtable = &k_os_stream_vtable;
    out_stream->stream_state = stream_st;
    out_stream->total_size_bytes = fsize;
    return ENGINE_RESULT_OK;
}

static EngineResult os_write_atomic(void *backend_state, StringView rel_path, ByteSpan content)
{
    VfsBackendOs *os_b = (VfsBackendOs *)backend_state;
    char full_path[VFS_MAX_OS_PATH_BYTES] = {0};
    char temp_path[VFS_MAX_OS_PATH_BYTES] = {0};
    size_t full_len = SIZE_ZERO;
    FILE *fp = NULL;
    bool write_ok = true;
    EngineResult status = (os_b != NULL && !os_b->is_read_only)
                              ? resolve_os_path(os_b, rel_path, full_path, sizeof(full_path), &full_len)
                              : ENGINE_RESULT_ERR_VFS_IO_FAILURE;
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    if ((full_len + VFS_TEMP_WRITE_SUFFIX_LEN + SIZE_ONE) > sizeof(temp_path)) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    ensure_os_parent_dirs(full_path, full_len, os_b->root_len);
    memcpy(temp_path, full_path, full_len);
    memcpy(temp_path + full_len, VFS_TEMP_WRITE_SUFFIX, VFS_TEMP_WRITE_SUFFIX_LEN + SIZE_ONE);
    fp = fopen(temp_path, VFS_OS_MODE_WRITE_BINARY);
    if (fp == NULL) {
        return ENGINE_RESULT_ERR_VFS_IO_FAILURE;
    }
    if (content.length_bytes > SIZE_ZERO &&
        fwrite(content.bytes, SIZE_ONE, content.length_bytes, fp) != content.length_bytes) {
        write_ok = false;
    }
    if (fclose(fp) != VFS_OS_CALL_OK || !write_ok) {
        (void)remove(temp_path);
        return ENGINE_RESULT_ERR_VFS_IO_FAILURE;
    }
    (void)remove(full_path);
    if (rename(temp_path, full_path) != VFS_OS_CALL_OK) {
        (void)remove(temp_path);
        return ENGINE_RESULT_ERR_VFS_IO_FAILURE;
    }
    return ENGINE_RESULT_OK;
}

static EngineResult os_destroy_cb(void *backend_state)
{
    return vfs_backend_os_destroy((VfsBackendOs *)backend_state);
}

static const VfsBackendVTable k_os_backend_vtable = {
    os_stat_entry, os_read_entire_file, os_open_stream, os_write_atomic, os_destroy_cb
};

EngineResult vfs_backend_os_create(
    Allocator *allocator, StringView root_directory, bool is_read_only, VfsBackendOs **out_os)
{
    VfsBackendOs *os_b = NULL;
    EngineResult status = ENGINE_RESULT_OK;
    if (out_os != NULL) {
        *out_os = NULL;
    }
    if (allocator == NULL || out_os == NULL ||
        string_view_is_empty(root_directory) || (root_directory.length_bytes + SIZE_ONE) > VFS_MAX_OS_PATH_BYTES) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    status = allocator_alloc_zeroed(allocator, sizeof(VfsBackendOs), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&os_b);
    if (status == ENGINE_RESULT_OK) {
        os_b->allocator = allocator;
        memcpy(os_b->root_dir, root_directory.bytes, root_directory.length_bytes);
        os_b->root_len = root_directory.length_bytes;
        os_b->is_read_only = is_read_only;
        *out_os = os_b;
    }
    return status;
}

EngineResult vfs_backend_os_destroy(VfsBackendOs *os_backend)
{
    return (os_backend != NULL)
               ? allocator_free(os_backend->allocator, os_backend, sizeof(VfsBackendOs))
               : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

VfsBackend vfs_backend_os_as_backend(VfsBackendOs *os_backend)
{
    VfsBackend b = {0};
    if (os_backend != NULL) {
        b.vtable = &k_os_backend_vtable;
        b.backend_state = os_backend;
        b.is_read_only = os_backend->is_read_only;
    }
    return b;
}
