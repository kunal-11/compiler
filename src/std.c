// debug stuff
#if BUILD_DEBUG
internal void
debug_log_info(Buffer str) {
    fprintf(stderr, "info: %.*s\n", (int)str.len, str.bytes);
}

internal void
debug_log_error(Buffer str) {
    fprintf(stderr, "error: %.*s\n", (int)str.len, str.bytes);
}
#else

internal void
debug_log_info(Buffer str) {}

internal void
debug_log_error(Buffer str) {}

#endif

internal void
debug_assert(bool ok, Buffer msg) {
    if (!ok) {
        debug_log_error(msg);
        UNREACHABLE;
    }
}

// math stuff
internal u32
fnv_hash(u32 init, Buffer buf) {
    for (usize i = 0; i < buf.len; i += 1) {
        init ^= buf.bytes[i];
        init *= FNV_PRIME;
    }
    return init;
}

// memory stuff
internal Buffer
buffer_slice(Buffer buf, usize start, usize end) {
    debug_assert(start <= end, STR_LIT("slice end not greater than start"));
    debug_assert(end <= buf.len, STR_LIT("slice end greater than buffer size"));
    return (Buffer){.bytes = buf.bytes + start, .len = end - start};
}

internal bool
buffer_eql(Buffer buf1, Buffer buf2) {
    if (buf1.len != buf2.len)
        return false;
    for (usize i = 0; i < buf1.len; i += 1) {
        if (buf1.bytes[i] != buf2.bytes[i])
            return false;
    }
    return true;
}

internal void
memcopy(u8 *dest, u8 *src, usize len) {
    for (usize i = 0; i < len; i += 1) {
        dest[i] = src[i];
    }
}

internal usize
align_down(usize val, usize align) {
    debug_assert(align > 0 && (align & (align - 1)) == 0, STR_LIT("alignment not power of 2"));
    return (val & ~(align - 1));
}

internal usize
align_up(usize val, usize align) {
    return align_down(val + align - 1, align);
}

// arena
internal void
arena_add_chunk(Arena *arena, usize len) {
    ArenaHeader *header = platform_memory_alloc(len);
    debug_assert(header != 0, STR_LIT("arena: memory alloc failed"));

    *header = (ArenaHeader){
        .prev = (ArenaHeader *)arena->bytes,
        .chunk_size = len,
    };
    arena->bytes = (u8 *)header;
    arena->max_len = len;
    arena->used = sizeof(ArenaHeader);
}

internal void
arena_free(Arena *arena) {
    ArenaHeader *header = (ArenaHeader *)arena->bytes;
    *arena = (Arena){0};
    while (header != 0) {
        ArenaHeader *prev = header->prev;
        platform_memory_free(header, header->chunk_size);
        header = prev;
    }
}

internal u8 *
arena_push_bytes(Arena *arena, usize len, usize align) {
    debug_assert(align <= PAGE_SIZE, STR_LIT("arena: alignment more than page size"));

    usize ptr = (usize)arena->bytes + arena->used;
    usize align_offset = align_up(ptr, align) - ptr;
    usize aligned_len = checked_add(align_offset, len);

    if (aligned_len > arena->max_len - arena->used) {
        align_offset = align_up(sizeof(ArenaHeader), align) - sizeof(ArenaHeader);
        aligned_len = checked_add(align_offset, len);

        usize chunk_len = MAX(ARENA_MIN_SIZE, checked_add(aligned_len, sizeof(ArenaHeader)));
        arena_add_chunk(arena, chunk_len);
    }

    arena->used += aligned_len;
    debug_assert(arena->used <= arena->max_len, STR_LIT("arena: OOB"));
    return arena->bytes + (arena->used - len);
}

internal Flusher
flusher_init(Arena *arena) {
    return (Flusher){
        .arena = arena,
        .chunk = arena->bytes,
        .used = arena->used,
    };
}

internal void
flusher_flush(Flusher flusher) {
    while (flusher.arena->bytes != flusher.chunk) {
        debug_assert(flusher.arena->bytes != 0, STR_LIT("flusher: arena empty"));
        ArenaHeader *header = (ArenaHeader *)flusher.arena->bytes;

        ArenaHeader *prev = header->prev;
        platform_memory_free(header, header->chunk_size);

        flusher.arena->bytes = (u8 *)prev;
        flusher.arena->max_len = prev == 0 ? 0 : prev->chunk_size;
    }
    flusher.arena->used = flusher.used;
}

// array list
internal ArrayList
array_list_init(u16 item_size) {
    debug_assert(item_size > 0 && item_size <= PAGE_SIZE, STR_LIT("arraylist: item size invalid"));

    ArrayList list;
    u8 *bytes = platform_memory_alloc(PAGE_SIZE);
    debug_assert(bytes != 0, STR_LIT("arraylist: page alloc failed"));

    list.bytes = bytes;
    list.len = 0;
    list.max_len = PAGE_SIZE / item_size;
    list.item_size = item_size;
    return list;
}

internal void
array_list_deinit(ArrayList *list) {
    if (list->bytes != 0) {
        if (!platform_memory_free(list->bytes, list->max_len * list->item_size)) {
            debug_log_error(STR_LIT("arraylist: free page failed"));
        }
        *list = (ArrayList){0};
    } else {
        debug_log_info(STR_LIT("arraylist: double free"));
    }
}

internal void *
array_list_get(ArrayList *list, usize idx) {
    debug_assert(idx < list->len, STR_LIT("arraylist: get OOB"));
    return list->bytes + idx * list->item_size;
}

internal void
array_list_grow(ArrayList *list) {
    debug_assert(list->bytes != 0, STR_LIT("arraylist: grow freed list"));
    usize new_len = checked_mul(list->max_len, 2);
    u8 *bytes = platform_memory_alloc(checked_mul(new_len, list->item_size));
    debug_assert(bytes != 0, STR_LIT("arraylist: page alloc failed"));

    memcopy(bytes, list->bytes, list->len * list->item_size);
    if (!platform_memory_free(list->bytes, list->max_len * list->item_size)) {
        debug_log_error(STR_LIT("arraylist: free page failed"));
    }
    list->bytes = bytes;
    list->max_len = new_len;
}

internal void
array_list_append(ArrayList *list, void *item) {
    debug_assert(list->bytes != 0, STR_LIT("arraylist: append to freed list"));
    if (list->len >= list->max_len) {
        array_list_grow(list);
    }
    debug_assert(list->len < list->max_len, STR_LIT("arraylist: grow invalid"));

    void *result = list->bytes + list->len * list->item_size;
    memcopy(result, item, list->item_size);
    list->len += 1;
}

// table
internal void
table_init(Table *table, u32 chunk_len, u16 item_size, u16 item_align) {
    debug_assert(item_size > 0 && chunk_len > 0, STR_LIT("table: invalid size"));
    table->arena = (Arena){0};
    table->chunk_len = chunk_len;
    table->item_size = item_size;
    table->item_align = item_align;
    table->chunk_sentinel = (TableChunk){
        .items = 0,
        .used = table->chunk_len,
        .next = &table->chunk_sentinel,
        .prev = &table->chunk_sentinel,
    };
}

internal void
table_deinit(Table *table) {
    if (table->item_size > 0) {
        arena_free(&table->arena);
        *table = (Table){0};
    } else {
        debug_log_info(STR_LIT("table: double free"));
    }
}

internal void *
table_append(Table *table) {
    debug_assert(table->item_size > 0, STR_LIT("table: append to freed table"));
    TableChunk *chunk = table->chunk_sentinel.prev;
    if (chunk->used >= table->chunk_len) {
        TableChunk *new_chunk = arena_push_struct(&table->arena, TableChunk);
        usize chunk_size = checked_mul(table->chunk_len, table->item_size);
        *new_chunk = (TableChunk){
            .items = arena_push_bytes(&table->arena, chunk_size, table->item_align),
            .used = 0,
            .next = &table->chunk_sentinel,
            .prev = table->chunk_sentinel.prev,
        };
        new_chunk->prev->next = new_chunk;
        table->chunk_sentinel.prev = new_chunk;
        chunk = new_chunk;
    }
    void *result = chunk->items + chunk->used * table->item_size;
    chunk->used += 1;
    return result;
}

internal TableIterator
table_itr_init(Table *table) {
    debug_assert(table->item_size > 0, STR_LIT("table: itr on freed table"));
    return (TableIterator){
        .table = table,
        .chunk = table->chunk_sentinel.next,
        .offset = 0,
    };
}

internal void *
table_itr_next(TableIterator *itr) {
    debug_assert(itr->table->item_size > 0, STR_LIT("table: itr on freed table"));
    if (itr->chunk == &itr->table->chunk_sentinel) {
        return 0;
    }

    if (itr->offset >= itr->chunk->used) {
        itr->chunk = itr->chunk->next;
        itr->offset = 0;
    }
    void *result = itr->chunk->items + itr->offset * itr->table->item_size;
    itr->offset += 1;
    return result;
}
