typedef struct {
    u32 id;
} StringId;

#define STRING_NULL ((StringId){.id = 0})

typedef struct {
    Buffer string;
    u32 hash;
    StringId next_in_hash;
} StringItem;

// strings are not copied into pools storage
// copy them to arena if file buffers are unloaded
typedef struct {
    GrowList buckets;
    GrowList strings;

    u32 bucket_count; // keep pow 2
    u32 string_count;
} StringPool;

#define STRING_POOL_LOAD_FACTOR 1.0f

internal StringPool
string_pool_init(void);

internal StringId
string_pool_get_id(StringPool *pool, Buffer string);

internal Buffer
string_pool_get_string(StringPool *pool, StringId id);
