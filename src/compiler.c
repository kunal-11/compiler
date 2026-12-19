#include "compiler.h"

#include "std.c"
#include "string_pool.c"
#include "type_pool.c"
#include "lexer.c"
#include "parser.c"

#if BUILD_DEBUG
#include "debug_printer.c"
#endif

internal Compilation *
compiler_init(void) {
    Arena arena = {0};
    Compilation *ctx = arena_push_struct(&arena, Compilation);
    *ctx = (Compilation){
        .arena = arena,
        .string_pool = string_pool_init(),
    };
    return ctx;
}

internal void
compiler_add_message(Compilation *ctx, Message msg) {
    grow_list_set(&ctx->messages, ctx->message_count, &msg);
    ctx->message_count += 1;
}

internal ItemId
compiler_add_item(Compilation *ctx, Item item) {
    ItemId result = {.id = ctx->item_count};
    grow_list_set(&ctx->items, ctx->item_count, &item);
    ctx->item_count += 1;
    return result;
}

internal File *
compiler_load_file(Compilation *ctx, char *path) {
    File *file = 0;
    PlatformFile *handle = 0;
    if (platform_file_open(path, &handle) != FileError_Success) {
        debug_log_error(STR_LIT("compiler: load file failed"));
        goto cleanup;
    }

    PlatformFileStats stats;
    if (platform_file_stats(handle, &stats) != FileError_Success) {
        debug_log_error(STR_LIT("compiler: stat file failed"));
        goto cleanup;
    }
    debug_assert(stats.size < ((u64)1 << 32), STR_LIT("compiler: file size more than 4gb"));

    Arena arena = {0};
    u8 *contents = arena_push_array(&arena, u8, stats.size);
    if (platform_file_read(handle, 0, contents, stats.size) != FileError_Success) {
        debug_log_error(STR_LIT("compiler: read file contents failed"));
        arena_free(&arena);
        goto cleanup;
    }

    file = arena_push_struct(&arena, File);
    file->arena = arena;
    file->contents = (Buffer){
        .bytes = contents,
        .len = stats.size,
    };

    ParserState state = parser_state_init(ctx, file);
    AstNode *node;
    while ((node = parser_parse_toplevel(&state)) != AST_NULL) {

#if BUILD_DEBUG
        ast_print_tree(ctx, node, 0, true);
        printf("\n");
#endif

        if (node != AST_POISON) {
            ItemType type;
            switch (node->type) {
                case Ast_ConstDecl: {
                    type = ItemType_ConstDecl;
                } break;

                case Ast_VarDecl: {
                    type = ItemType_VarDecl;
                } break;

                default: {
                    type = ItemType_Invalid;
                    debug_assert(false, STR_LIT("parser: unsupported item type"));
                } break;
            }
            Item item = {
                .file = file,
                .type = type,
                .decl =
                    {
                        .name = node->decl.name,
                        .type = node->decl.type,
                        .value = node->decl.value,
                    },
            };
            compiler_add_item(ctx, item);
        }
    }
    parser_state_deinit(&state);

cleanup:
    if (handle != 0) {
        platform_file_close(handle);
    }
    return file;
}
