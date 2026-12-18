
// eval value
typedef enum {
    EvalValue_Pending,
    EvalValue_Poison,

    EvalValue_NoReturn,
    EvalValue_Void,
    EvalValue_Undef,
    EvalValue_Int,
    EvalValue_Bool,
    EvalValue_Type,
    EvalValue_FnLit,

    EvalValue_Runtime,
} EvalValueFormat;

typedef struct EvalValue {
    TypeId type;
    EvalValueFormat format;
    union {
        i64 integer;
        bool boolean;
        TypeId type_val;
        // FnId fn_lit;
        // TirInstId runtime;
    };
} EvalValue;

#define EVAL_VALUE_POISON ((EvalValue){.format = EvalValue_Poison})

#define EVAL_VALUE_NORETURN                                                                       \
    ((EvalValue){.format = EvalValue_NoReturn, .type = TYPE_ID(Type_NoReturn)})

typedef struct {
    Compilation *ctx;
    File *file;
    Namespace *ns;
} EvalState;

internal EvalValue
eval_node(EvalState *state, AstNode *node) {
    debug_assert(node != AST_NULL, STR_LIT("eval: null node"));
    if (node == AST_POISON) {
        return EVAL_VALUE_POISON;
    }

    EvalValue result = EVAL_VALUE_POISON;
    switch (node->type) {
        case Ast_ConstDecl: {

        } break;
    }
    return result;
}
