internal StringPool
string_pool_init(void) {
    debug_assert(is_pow2(PAGE_SIZE), STR_LIT("string pool: page size not pow 2"));

    StringPool pool = {
        .string_count = 1,
    };
    grow_list_resize(&pool.buckets, PAGE_SIZE * sizeof(StringId));
    pool.bucket_count = PAGE_SIZE;
    return pool;
}

internal void
string_pool_grow_buckets(StringPool *pool) {
    debug_log_info(STR_LIT("TODO: string pool grow!"));
    (void)pool;
}

internal StringItem *
string_pool_get_item(StringPool *pool, StringId id) {
    debug_assert(id.id > 0 && id.id < pool->string_count, STR_LIT("string pool: id OOB"));
    return grow_list_get(&pool->strings, id.id, StringItem);
}

internal StringId
string_pool_get_id(StringPool *pool, Buffer string) {
    u32 hash = fnv_hash(FNV_INIT, string);
    StringId *slot = grow_list_get(&pool->buckets, hash & (pool->bucket_count - 1), StringId);
    while (slot->id != STRING_NULL.id) {
        StringItem *item = string_pool_get_item(pool, *slot);
        if (item->hash == hash && buffer_eql(string, item->string)) {
            break;
        }
        slot = &item->next_in_hash;
    }

    StringId result = *slot;
    if (slot->id == STRING_NULL.id) {
        slot->id = pool->string_count;
        result = *slot;

        StringItem item = {.string = string, .hash = hash, .next_in_hash = STRING_NULL};
        grow_list_set(&pool->strings, pool->string_count, &item);
        pool->string_count += 1;

        if ((f32)pool->string_count > (f32)pool->bucket_count * STRING_POOL_LOAD_FACTOR) {
            string_pool_grow_buckets(pool);
        }
    }
    return result;
}

internal Buffer
string_pool_get_string(StringPool *pool, StringId id) {
    return string_pool_get_item(pool, id)->string;
}
