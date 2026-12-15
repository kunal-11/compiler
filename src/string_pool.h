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
    StringId *buckets;
    u32 bucket_count; // assume pow 2

    ArrayList strings;
} StringPool;

#define STRING_POOL_LOAD_FACTOR 1.0f

internal void
string_pool_init(StringPool *pool);

internal StringId
string_pool_get_id(StringPool *pool, Buffer string);

internal Buffer
string_pool_get_string(StringPool *pool, StringId id);
