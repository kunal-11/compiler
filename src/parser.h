typedef enum {
    Op_Invalid,

    Op_Add,
    Op_Subtract,

    Op_Mul,
    Op_Div,
    Op_Mod,

    Op_Negate,
} Operator;

typedef enum {
    Ast_ConstDecl,
    Ast_VarDecl,

    Ast_Assign,
    Ast_Ret,

    Ast_Identifier,
    Ast_FnType,

    Ast_PrefixOp,
    Ast_InfixOp,

    Ast_FnLit,
    Ast_NumLit,
    Ast_UndefLit,
    Ast_BoolLit,
} AstNodeType;

typedef struct AstNode AstNode;

typedef struct {
    StringId name;
    AstNode *type; // can be null for inferred types
    AstNode *value;
} AstDecl;

typedef struct {
    StringId name;
} AstIdentifier;

typedef struct {
    StringId name; // can be null for typedefs
    AstNode *type;
} AstFnParam;

typedef struct {
    AstFnParam *args;
    u32 arg_count;

    AstFnParam *rets;
    u32 ret_count;
} AstFnType;

typedef struct {
    AstNode **stmts;
    u32 count;
} AstBlock;

typedef struct {
    AstFnType type;
    AstBlock body;
} AstFnLit;

typedef struct {
    AstNode **values;
    u32 value_count;
} AstRet;

typedef struct {
    AstNode *lhs;
    AstNode *rhs;
} AstAssign;

typedef struct {
    Operator op;
    AstNode *expr;
} AstPrefixOp;

typedef struct {
    Operator op;
    AstNode *lhs;
    AstNode *rhs;
} AstInfixOp;

struct AstNode {
    u32 pos;
    AstNodeType type;
    union {
        AstDecl decl;
        AstIdentifier identifier;

        AstFnType fn_type;
        AstFnLit fn_lit;

        AstRet ret;
        AstPrefixOp prefix_op;
        AstInfixOp infix_op;
        AstAssign assign;

        u64 num_lit;
        bool bool_lit;
    };
};

#define AST_NULL ((AstNode *)0)
#define AST_POISON ((AstNode *)1)

#define PARSER_LOOKAHEAD 2

typedef struct {
    Compilation *ctx;
    File *file;

    u32 file_cursor;
    Token token[PARSER_LOOKAHEAD];
    bool token_filled[PARSER_LOOKAHEAD];

    ArrayList collector;
} ParserState;

internal ParserState
parser_state_init(Compilation *ctx, File *file);

internal void
parser_state_deinit(ParserState *state);

// returns AST_NULL on eof
// returns AST_POISON on error
internal AstNode *
parser_parse_toplevel(ParserState *state);
