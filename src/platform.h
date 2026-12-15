// memory mangement
#define PAGE_SIZE (4 * KB)

// allocates memory rounded up to multiple of PAGE_SIZE
// result is aligned to page size, returns 0 on failure
void *
platform_memory_alloc(usize size);

// returns true on success
bool
platform_memory_free(void *mem, usize len);

// file handeling
typedef struct PlatformFile PlatformFile;

typedef enum {
    FileError_Success,
    FileError_Unknown,
    FileError_UnexpectedEof,
} PlatformFileError;

PlatformFileError
platform_file_open(char *path, PlatformFile **out);

void
platform_file_close(PlatformFile *handle);

typedef struct {
    u64 size;
} PlatformFileStats;

PlatformFileError
platform_file_stats(PlatformFile *handle, PlatformFileStats *out);

PlatformFileError
platform_file_read(PlatformFile *handle, u64 offset, u8 *bytes, usize len);
