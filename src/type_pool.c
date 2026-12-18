internal u32
type_hash(Type type) {
    u32 hash = fnv_hash(FNV_INIT, to_buffer(&type.format));
    switch (type.format) {
        case TypeFormat_NoReturn:
        case TypeFormat_Void:
        case TypeFormat_TypeId:
        case TypeFormat_CompUndef:
        case TypeFormat_CompInt:
        case TypeFormat_CompFloat:
        case TypeFormat_Bool:
        case TypeFormat_Usize:
        case TypeFormat_Isize: {
        } break;

        case TypeFormat_None: {
            UNREACHABLE;
        } break;

        case TypeFormat_FixedInt: {
            hash = fnv_hash(hash, to_buffer(&type.fixed_int.is_signed));
            hash = fnv_hash(hash, to_buffer(&type.fixed_int.width));
        } break;

        case TypeFormat_Float: {
            hash = fnv_hash(hash, to_buffer(&type.float_format));
        } break;

        case TypeFormat_Ptr: {
            hash = fnv_hash(hash, to_buffer(&type.ptr_info.to.id));
        } break;

        case TypeFormat_Fn: {
            hash = fnv_hash(hash, to_buffer(&type.fn.args_count));
            for (u32 i = 0; i < type.fn.args_count; i += 1) {
                TypeId arg_type = type.fn.args[i];
                hash = fnv_hash(hash, to_buffer(&arg_type));
            }

            for (u32 i = 0; i < type.fn.rets_count; i += 1) {
                TypeId ret_type = type.fn.rets[i];
                hash = fnv_hash(hash, to_buffer(&ret_type));
            }
        } break;
    }
    return hash;
}

internal bool
type_eql(Type t1, Type t2) {
    if (t1.format != t2.format) {
        return false;
    }
    bool result = false;
    switch (t1.format) {
        case TypeFormat_None: {
            UNREACHABLE;
        } break;

        case TypeFormat_NoReturn:
        case TypeFormat_Void:
        case TypeFormat_TypeId:
        case TypeFormat_CompUndef:
        case TypeFormat_CompInt:
        case TypeFormat_CompFloat:
        case TypeFormat_Bool:
        case TypeFormat_Usize:
        case TypeFormat_Isize: {
            result = true;
        } break;

        case TypeFormat_FixedInt: {
            result = t1.fixed_int.is_signed == t2.fixed_int.is_signed &&
                     t1.fixed_int.width == t2.fixed_int.width;
        } break;

        case TypeFormat_Float: {
            result = t1.float_format == t2.float_format;
        } break;

        case TypeFormat_Ptr: {
            result = t1.ptr_info.to.id == t2.ptr_info.to.id;
        } break;

        case TypeFormat_Fn: {
            result = true;
            if (t1.fn.args_count != t2.fn.args_count || t1.fn.rets_count != t2.fn.rets_count) {
                result = false;
                break;
            }

            for (u32 i = 0; i < t1.fn.args_count; i += 1) {
                if (t1.fn.args[i].id != t2.fn.args[i].id) {
                    result = false;
                    break;
                }
            }
            if (!result) {
                break;
            }

            for (u32 i = 0; i < t1.fn.rets_count; i += 1) {
                if (t1.fn.rets[i].id != t2.fn.rets[i].id) {
                    result = false;
                    break;
                }
            }
        } break;
    }
    return result;
}

internal Type *
type_pool_get_type(TypePool *pool, TypeId id) {
    debug_assert(id.id > 0 && id.id < pool->type_count, STR_LIT("type pool: id OOB"));
    return grow_list_get(&pool->types, id.id, Type);
}

internal TypeId *
type_pool_get_slot(TypePool *pool, Type type) {
    u32 hash_slot = type_hash(type) & (pool->bucket_count - 1);
    TypeId *result = grow_list_get(&pool->buckets, hash_slot, TypeId);
    while (result->id != Type_None) {
        Type *item = type_pool_get_type(pool, *result);
        if (type_eql(type, *item)) {
            break;
        }
        result = &item->next_in_hash;
    }
    return result;
}

internal TypePool *
type_pool_init(void) {
    Arena arena = {0};
    TypePool *pool = arena_push_struct(&arena, TypePool);
    *pool = (TypePool){
        .arena = arena,
        .type_count = Type_FirstCustom,
    };

    grow_list_resize(&pool->buckets, PAGE_SIZE * sizeof(TypeId));
    pool->bucket_count = PAGE_SIZE;

    for (u32 i = 1; i < Type_FirstCustom; i += 1) {
        Type type = {
            .format = i,
            .next_in_hash = TYPE_ID(Type_None),
        };
        grow_list_set(&pool->types, i, &type);
        TypeId *slot = type_pool_get_slot(pool, type);
        *slot = TYPE_ID(i);
    }
    return pool;
}

internal Type
type_pool_get_info(TypePool *pool, TypeId id) {
    return *type_pool_get_type(pool, id);
}

internal void
type_pool_grow_buckets(TypePool *pool) {
    debug_log_info(STR_LIT("TODO: type pool grow!"));
    (void)pool;
}

internal TypeId
type_pool_get_type_id(TypePool *pool, Type type) {
    TypeId *slot = type_pool_get_slot(pool, type);
    TypeId result = *slot;
    if (slot->id == Type_None) {
        slot->id = pool->type_count;
        result = *slot;

        type.next_in_hash = TYPE_ID(Type_None);
        if (type.format == TypeFormat_Fn) {
            TypeId *args = arena_push_array(&pool->arena, TypeId, type.fn.args_count);
            memcopy((u8 *)args, (u8 *)type.fn.args, type.fn.args_count * sizeof(TypeId));
            type.fn.args = args;

            TypeId *rets = arena_push_array(&pool->arena, TypeId, type.fn.rets_count);
            memcopy((u8 *)rets, (u8 *)type.fn.rets, type.fn.rets_count * sizeof(TypeId));
            type.fn.rets = rets;
        }

        grow_list_set(&pool->types, pool->type_count, &type);
        pool->type_count += 1;

        if ((f32)pool->type_count > (f32)pool->bucket_count * TYPE_POOL_LOAD_FACTOR) {
            type_pool_grow_buckets(pool);
        }
    }
    return result;
}
