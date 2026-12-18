#include <stddef.h>
#include <stdint.h>

typedef uint8_t u8;
typedef int8_t i8;

typedef uint16_t u16;
typedef int16_t i16;

typedef uint32_t u32;
typedef int32_t i32;

typedef uint64_t u64;
typedef int64_t i64;

typedef size_t usize;

typedef float f32;
typedef double f64;

typedef _Bool bool;
#define true 1
#define false 0

#define internal static
#define local_persist static
#define global_variable static

#define ARRAY_COUNT(a) (sizeof(a) / sizeof((a)[0]))

typedef struct {
    u8 *bytes;
    usize len;
} Buffer;

#define STR_LIT(s) ((Buffer){.bytes = ((u8 *)s), .len = sizeof(s) - 1})

// debug stuff
#if BUILD_DEBUG

#include <stdio.h>
#define UNREACHABLE __builtin_debugtrap()

#else

#define UNREACHABLE __builtin_trap()

#endif

internal void
debug_log_info(Buffer str);

internal void
debug_log_error(Buffer str);

internal void
debug_assert(bool ok, Buffer msg);

// math stuff
#define checked_add(a, b)                                                                         \
    __extension__({                                                                               \
        __typeof__(a) res_checked__;                                                              \
        if (__builtin_add_overflow((a), (b), &res_checked__)) {                                   \
            debug_assert(false, STR_LIT("add overflowed!"));                                      \
        }                                                                                         \
        res_checked__;                                                                            \
    })

#define checked_mul(a, b)                                                                         \
    __extension__({                                                                               \
        __typeof__(a) res_checked__;                                                              \
        if (__builtin_mul_overflow((a), (b), &res_checked__)) {                                   \
            debug_assert(false, STR_LIT("mul overflowed!"));                                      \
        }                                                                                         \
        res_checked__;                                                                            \
    })

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

#define is_pow2(v) ((v) > 0 && (((v) & ((v) - 1)) == 0))

#define FNV_INIT 0x811C9DC5
#define FNV_PRIME 0x01000193

internal u32
fnv_hash(u32 init, Buffer buf);

// memory
#define KB ((usize)1 << 10)
#define MB ((usize)1 << 20)
#define GB ((usize)1 << 30)

internal void
memcopy(u8 *dest, u8 *src, usize len);

internal Buffer
buffer_slice(Buffer buf, usize start, usize end);

internal bool
buffer_eql(Buffer buf1, Buffer buf2);

#define to_buffer(val) ((Buffer){.bytes = (u8 *)(val), .len = sizeof(*(val))})

#define array_to_buffer(val, count)                                                               \
    ((Buffer){.bytes = (u8 *)(val), .len = checked_mul(sizeof(*(val)), count)})

// arena
typedef struct ArenaHeader {
    // null in case of first chunk
    struct ArenaHeader *prev;
    usize chunk_size;
} ArenaHeader;

#define ARENA_MIN_SIZE (1 * MB)

typedef struct {
    u8 *bytes;
    usize used;
    usize max_len;
} Arena;

internal u8 *
arena_push_bytes(Arena *arena, usize len, usize align);

internal void
arena_free(Arena *arena);

#define arena_push_struct(arena, Type)                                                            \
    ((Type *)arena_push_bytes((arena), sizeof(Type), __alignof__(Type)))

#define arena_push_array(arena, Type, len)                                                        \
    ((Type *)arena_push_bytes((arena), checked_mul(sizeof(Type), (len)), __alignof__(Type)))

typedef struct {
    Arena *arena;
    u8 *chunk;
    usize used;
} Flusher;

internal Flusher
flusher_init(Arena *arena);

internal void
flusher_flush(Flusher flusher);

// growable list
// new memory is zero, cap is page aligned
// write may auto resize if needed
// resize may invalidate pointers
typedef struct {
    u8 *bytes;
    usize cap;
} GrowList;

#define grow_list_get(list, idx, type)                                                            \
    ((type *)grow_list_read(list, checked_mul(sizeof(type), idx), sizeof(type)))

#define grow_list_set(list, idx, val)                                                             \
    grow_list_write(list, checked_mul(sizeof(*(val)), idx), to_buffer(val))

internal void
grow_list_resize(GrowList *list, usize cap);

internal void *
grow_list_read(GrowList *list, usize offset, usize len);

internal void
grow_list_write(GrowList *list, usize offset, Buffer buf);

internal void
grow_list_deinit(GrowList *list);
