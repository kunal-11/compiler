internal StringPool
string_pool_init(void) {
    debug_assert(is_pow2(PAGE_SIZE), STR_LIT("string pool: page size not pow 2"));

    StringPool pool;
    pool.strings = array_list_init_type(StringItem);
    StringItem null_item = {0};
    array_list_append(&pool.strings, &null_item);

    pool.buckets = platform_memory_alloc(PAGE_SIZE * sizeof(StringId));
    debug_assert(pool.buckets != 0, STR_LIT("string pool: bucket alloc failed"));
    pool.bucket_count = PAGE_SIZE / sizeof(StringId);
    return pool;
}

internal void
string_pool_grow_buckets(StringPool *pool) {
    debug_log_info(STR_LIT("TODO: string pool grow!"));
    (void)pool;
}

internal StringId
string_pool_get_id(StringPool *pool, Buffer string) {
    u32 hash = fnv_hash(FNV_INIT, string);
    StringId *slot = &pool->buckets[hash & (pool->bucket_count - 1)];
    while (slot->id != STRING_NULL.id) {
        StringItem *item = array_list_get(&pool->strings, slot->id);
        if (item->hash == hash && buffer_eql(string, item->string)) {
            break;
        }
        slot = &item->next_in_hash;
    }

    StringId result;
    if (slot->id == STRING_NULL.id) {
        StringItem item = {.string = string, .hash = hash, .next_in_hash = STRING_NULL};
        slot->id = (u32)pool->strings.len;
        result = *slot;
        array_list_append(&pool->strings, &item);
        if ((f32)pool->strings.len > (f32)pool->bucket_count * STRING_POOL_LOAD_FACTOR) {
            string_pool_grow_buckets(pool);
        }
    } else {
        result = *slot;
    }
    return result;
}

internal Buffer
string_pool_get_string(StringPool *pool, StringId id) {
    StringItem *item = array_list_get(&pool->strings, id.id);
    return item->string;
}
