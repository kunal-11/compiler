#include "std.h"
#include "platform.h"
#include "string_pool.h"
#include "type_pool.h"
#include "lexer.h"
#include "ast.h"

typedef struct {
    Arena arena;
    Buffer contents;
} File;

typedef struct {
    u32 id;
} ItemId;

typedef enum {
    ItemType_Invalid,

    ItemType_ConstDecl,
    ItemType_VarDecl,
} ItemType;

typedef struct {
    StringId name;
    AstNode *type;
    AstNode *value;
} DeclItem;

typedef struct {
    File *file;
    ItemType type;
    union {
        DeclItem decl;
    };
} Item;

typedef enum {
    Message_UnexpectedToken,
    Message_DeclTypeExpected,
    Message_ParenListReturnEmpty,
    Message_MalformedNumLit,

    Message_UnexpectedOp,
    Message_ExpectedExpr,

    Message_NameConflict,
} MessageType;

typedef enum {
    Severity_Info,
    Severity_Warn,
    Severity_Error,
} MessageSeverity;

typedef struct {
    File *file;
    u32 offset;

    MessageSeverity severity;
    MessageType type;
    union {
        TokenType expected_token;
        ItemId existing_name;
    };
} Message;

typedef struct {
    Arena arena;
    StringPool string_pool;

    GrowList items;
    u32 item_count;

    GrowList messages;
    u32 message_count;
} Compilation;

internal Compilation *
compiler_init(void);

internal void
compiler_add_message(Compilation *ctx, Message msg);

internal File *
compiler_load_file(Compilation *ctx, char *path);

#include "parser.h"
#include "analysis.h"

#if BUILD_DEBUG
#include "debug_printer.h"
#endif
