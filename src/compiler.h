#include "std.h"
#include "platform.h"
#include "string_pool.h"

#include "lexer.h"
#include "ast.h"
#include "parser.h"

typedef struct {
    Arena arena;
    Buffer contents;
} File;

typedef enum {
    Message_UnexpectedToken,
    Message_DeclTypeExpected,
    Message_ParenListReturnEmpty,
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
    };
} Message;

typedef struct {
    Arena arena;
    Table files;

    StringPool string_pool;
    ArrayList messages;
} Compilation;

internal Compilation *
compiler_init(void);

internal void
compiler_add_message(Compilation *ctx, Message msg);

internal File *
compiler_load_file(Compilation *ctx, char *path);
