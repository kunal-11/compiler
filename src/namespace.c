internal Namespace *
namespace_init(void) {
    debug_assert(is_pow2(PAGE_SIZE), STR_LIT("ns: page size not pow 2"));

    Arena arena = {0};
    Namespace *ns = arena_push_struct(&arena, Namespace);
    *ns = (Namespace){
        .arena = arena,
    };
    grow_list_resize(&ns->buckets, PAGE_SIZE * sizeof(Name *));
    ns->bucket_count = PAGE_SIZE;
    return ns;
}

internal void
namespace_grow_buckets(Namespace *ns) {
    debug_log_info(STR_LIT("TODO: namespace grow!"));
    (void)ns;
}

internal Name *
namespace_find_name(Namespace *ns, StringId name_id) {
    u32 hash_slot = name_id.id & (ns->bucket_count - 1);
    Name *name = *grow_list_get(&ns->buckets, hash_slot, Name *);
    while (name != NAME_NULL && name->name.id != name_id.id) {
        name = name->next_in_hash;
    }
    return name;
}

internal NameAddResult
namespace_add_name(Namespace *ns, File *file, AstNode *node) {
    debug_assert(node != AST_NULL && node != AST_POISON &&
                     (node->type == Ast_VarDecl || node->type == Ast_ConstDecl),
                 STR_LIT("ns: invalid node"));

    u32 hash_slot = node->decl.name.id & (ns->bucket_count - 1);
    Name **slot = grow_list_get(&ns->buckets, hash_slot, Name *);
    while (*slot != NAME_NULL) {
        Name *name = *slot;
        if (name->name.id == node->decl.name.id) {
            break;
        }
        slot = &name->next_in_hash;
    }

    NameAddResult result;
    if (*slot != NAME_NULL) {
        result.redeclared = true;
        result.old_name = *slot;
    } else {
        Name *name = arena_push_struct(&ns->arena, Name);
        name->name = node->decl.name;
        name->file = file;
        name->node = node;
        name->next_in_hash = NAME_NULL;
        ns->name_count += 1;
        *slot = name;
        if ((f32)ns->name_count > (f32)ns->bucket_count * NAMESPACE_LOAD_FACTOR) {
            namespace_grow_buckets(ns);
        }

        result.redeclared = false;
        result.old_name = NAME_NULL;
    }

    return result;
}
