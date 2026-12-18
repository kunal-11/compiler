#define _POSIX_C_SOURCE 200809L
#include "compiler.c"

global_variable char *test_file = "testdata/mod1/test.pnx";

int
main(void) {
    Compilation *ctx = compiler_init();
    compiler_load_module(ctx, test_file);
    return 0;
}

#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>

// used malloc of file handles, remove when its lifetime is clear
#include <stdlib.h>

void *
platform_memory_alloc(usize size) {
    debug_assert(size > 0, STR_LIT("linux: mmap 0 memory"));
    if ((size % PAGE_SIZE) != 0) {
        debug_log_info(STR_LIT("linux: mmap not a multiple of page size"));
    }

    void *mem = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (mem == MAP_FAILED) {
        debug_log_error(STR_LIT("linux: mmap failed"));
        return 0;
    }
    return mem;
}

bool
platform_memory_free(void *mem, usize len) {
    return munmap(mem, len) == 0;
}

struct PlatformFile {
    int fd;
};

PlatformFileError
platform_file_open(char *path, PlatformFile **out) {
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd == -1) {
        debug_log_error(STR_LIT("linux: error opening file"));
        return FileError_Unknown;
    }

    PlatformFile *file = malloc(sizeof(PlatformFile));
    if (file == 0) {
        debug_log_error(STR_LIT("linux: alloc file handle failed"));
        close(fd);
        return FileError_Unknown;
    }

    *file = (PlatformFile){.fd = fd};
    *out = file;
    return FileError_Success;
}

void
platform_file_close(PlatformFile *handle) {
    if (close(handle->fd) != 0) {
        debug_log_error(STR_LIT("linux: file close failed"));
    }
    free(handle);
}

PlatformFileError
platform_file_stats(PlatformFile *handle, PlatformFileStats *out) {
    struct stat st;
    if (fstat(handle->fd, &st) == -1) {
        debug_log_error(STR_LIT("linux: file stat failed"));
        return FileError_Unknown;
    }
    if (!S_ISREG(st.st_mode)) {
        debug_log_error(STR_LIT("linux: file stat invalid file type"));
        return FileError_Unknown;
    }
    *out = (PlatformFileStats){
        .size = (u64)st.st_size,
    };
    return FileError_Success;
}

PlatformFileError
platform_file_read(PlatformFile *handle, u64 offset, u8 *bytes, usize len) {
    debug_assert(((checked_add(offset, len)) & ((u64)1 << 63)) == 0,
                 STR_LIT("linux: file read offset OOB"));

    usize read_len = 0;
    while (read_len < len) {
        ssize_t chunk_len =
            pread(handle->fd, bytes + read_len, len - read_len, (off_t)(offset + read_len));
        if (chunk_len == -1) {
            if (errno == EINTR) {
                continue;
            }
            debug_log_error(STR_LIT("linux: file read failed"));
            return FileError_Unknown;
        }
        if (chunk_len == 0) {
            debug_log_error(STR_LIT("linux: file read unexpected eof"));
            return FileError_UnexpectedEof;
        }

        debug_assert(chunk_len > 0, STR_LIT("linux: file read len invalid"));
        read_len += (usize)chunk_len;
    }
    return FileError_Success;
}
