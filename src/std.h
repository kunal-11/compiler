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

// arraylist
typedef struct {
    u8 *bytes;
    usize len;
    usize max_len;

    u16 item_size;
} ArrayList;

#define array_list_init_type(T) array_list_init(sizeof(T))

internal ArrayList
array_list_init(u16 item_size);

internal void *
array_list_get(ArrayList *list, usize idx);

internal void
array_list_append(ArrayList *list, void *item);

internal void
array_list_deinit(ArrayList *list);

typedef struct TableChunk {
    u8 *items;
    usize used;

    struct TableChunk *next;
    struct TableChunk *prev;
} TableChunk;

typedef struct {
    Arena arena;
    TableChunk chunk_sentinel;
    u32 chunk_len;

    u16 item_size;
    u16 item_align;
} Table;

typedef struct {
    Table *table;
    TableChunk *chunk;
    u32 offset;
} TableIterator;

#define table_init_type(table, chunk_len, T)                                                      \
    table_init(table, chunk_len, sizeof(T), __alignof__(T))

internal void
table_init(Table *table, u32 chunk_len, u16 item_size, u16 item_align);

internal void *
table_append(Table *table);

internal TableIterator
table_itr_init(Table *table);

internal void *
table_itr_next(TableIterator *itr);

internal void
table_deinit(Table *table);
