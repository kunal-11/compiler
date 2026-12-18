#define PARSER_LOOKAHEAD 2

typedef struct {
    Compilation *ctx;
    File *file;

    u32 file_cursor;
    Token token[PARSER_LOOKAHEAD];
    bool token_filled[PARSER_LOOKAHEAD];

    GrowList collector;
    usize collect_len;
} ParserState;

internal ParserState
parser_state_init(Compilation *ctx, File *file);

internal void
parser_state_deinit(ParserState *state);

// returns AST_NULL on eof
// returns AST_POISON on error
internal AstNode *
parser_parse_toplevel(ParserState *state);
