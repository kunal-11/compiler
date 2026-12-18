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

// growable list
internal void
grow_list_resize(GrowList *list, usize cap) {
    if (cap > list->cap) {
        cap = align_up(cap, PAGE_SIZE);
        u8 *bytes = platform_memory_alloc(cap);
        debug_assert(bytes != 0, STR_LIT("growlist: page alloc failed"));
        memcopy(bytes, list->bytes, list->cap);

        if (list->bytes != 0) {
            if (!platform_memory_free(list->bytes, list->cap)) {
                debug_log_error(STR_LIT("growlist: free page failed"));
            }
        }
        list->bytes = bytes;
        list->cap = cap;
    }
}

internal void
grow_list_deinit(GrowList *list) {
    if (list->bytes != 0) {
        if (!platform_memory_free(list->bytes, list->cap)) {
            debug_log_error(STR_LIT("growlist: free page failed"));
        }
        *list = (GrowList){0};
    }
}

internal void *
grow_list_read(GrowList *list, usize offset, usize len) {
    debug_assert(checked_add(offset, len) <= list->cap, STR_LIT("growlist: get OOB"));
    return list->bytes + offset;
}

internal void
grow_list_write(GrowList *list, usize offset, Buffer buf) {
    usize write_end = checked_add(offset, buf.len);
    if (write_end > list->cap) {
        usize new_cap = MAX(write_end, checked_mul(list->cap, 2));
        grow_list_resize(list, new_cap);
    }
    debug_assert(write_end <= list->cap, STR_LIT("growlist: resize failed"));
    memcopy(list->bytes + offset, buf.bytes, buf.len);
}
