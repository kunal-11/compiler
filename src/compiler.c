#include "compiler.h"

#include "std.c"
#include "string_pool.c"
#include "lexer.c"
#include "parser.c"

internal Compilation *
compiler_init(void) {
    Arena arena = {0};
    Compilation *ctx = arena_push_struct(&arena, Compilation);
    ctx->arena = arena;
    ctx->messages = array_list_init_type(Message);
    table_init_type(&ctx->files, 1024, File);
    return ctx;
}

internal void
compiler_add_message(Compilation *ctx, Message msg) {
    array_list_append(&ctx->messages, &msg);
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

    file = table_append(&ctx->files);
    file->arena = arena;
    file->contents = (Buffer){
        .bytes = contents,
        .len = stats.size,
    };

    u32 pos = 0;
    Token token;
    while ((token = lexer_lex_token(file->contents, pos)).type != Token_Eof) {
        Buffer token_str = buffer_slice(file->contents, token.begin, token.end);
        printf("token: %.*s\n", (int)token_str.len, token_str.bytes);
        pos = token.end;
    }

cleanup:
    if (handle != 0) {
        platform_file_close(handle);
    }
    return file;
}
