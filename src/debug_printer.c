internal void
print_operator(Operator op) {
    switch (op) {
        case Op_Add: {
            printf("+");
        } break;

        case Op_Negate:
        case Op_Subtract: {
            printf("-");
        } break;

        case Op_Mul: {
            printf("*");
        } break;

        case Op_Div: {
            printf("/");
        } break;

        case Op_Mod: {
            printf("%%");
        } break;

        case Op_Invalid: {
            UNREACHABLE;
        } break;
    }
}

global_variable Buffer tree_fmt_self_middle = STR_LIT("├── ");
global_variable Buffer tree_fmt_self_last = STR_LIT("└── ");

global_variable Buffer tree_fmt_child_middle = STR_LIT("│   ");
global_variable Buffer tree_fmt_child_last = STR_LIT("    ");

global_variable u8 ast_print_buf[2048];

internal void
ast_print_param(Compilation *ctx, AstFnParam *param, u32 prefix_len, bool is_last, bool is_arg) {
    Buffer child_fmt = is_last ? tree_fmt_child_last : tree_fmt_child_middle;
    for (u32 i = 0; i < child_fmt.len; i += 1) {
        debug_assert(prefix_len + i < ARRAY_COUNT(ast_print_buf), STR_LIT("ast print buf OOM"));
        ast_print_buf[prefix_len + i] = child_fmt.bytes[i];
    }
    u32 child_prefix_len = prefix_len + (u32)child_fmt.len;

    Buffer self_fmt = is_last ? tree_fmt_self_last : tree_fmt_self_middle;
    printf("%.*s%.*s", (int)prefix_len, ast_print_buf, (int)self_fmt.len, self_fmt.bytes);

    if (is_arg) {
        printf("arg");
    } else {
        printf("ret");
    }
    if (param->name.id != STRING_NULL.id) {
        Buffer name = string_pool_get_string(&ctx->string_pool, param->name);
        printf(": %.*s", (int)name.len, name.bytes);
    }
    printf("\n");
    ast_print_tree(ctx, param->type, child_prefix_len, true);
}

internal void
ast_print_tree(Compilation *ctx, AstNode *node, u32 prefix_len, bool is_last) {
    debug_assert(node != AST_NULL, STR_LIT("print null ast node"));

    Buffer child_fmt = is_last ? tree_fmt_child_last : tree_fmt_child_middle;
    for (u32 i = 0; i < child_fmt.len; i += 1) {
        debug_assert(prefix_len + i < ARRAY_COUNT(ast_print_buf), STR_LIT("ast print buf OOM"));
        ast_print_buf[prefix_len + i] = child_fmt.bytes[i];
    }
    u32 child_prefix_len = prefix_len + (u32)child_fmt.len;

    Buffer self_fmt = is_last ? tree_fmt_self_last : tree_fmt_self_middle;
    printf("%.*s%.*s", (int)prefix_len, ast_print_buf, (int)self_fmt.len, self_fmt.bytes);

    if (node == AST_POISON) {
        printf("POISON\n");
        return;
    }
    switch (node->type) {
        case Ast_ConstDecl: {
            Buffer name = string_pool_get_string(&ctx->string_pool, node->decl.name);
            printf("const: %.*s\n", (int)name.len, name.bytes);
            if (node->decl.type != AST_NULL) {
                ast_print_tree(ctx, node->decl.type, child_prefix_len, false);
            }
            ast_print_tree(ctx, node->decl.value, child_prefix_len, true);
        } break;

        case Ast_VarDecl: {
            Buffer name = string_pool_get_string(&ctx->string_pool, node->decl.name);
            printf("var: %.*s\n", (int)name.len, name.bytes);
            if (node->decl.type != AST_NULL) {
                ast_print_tree(ctx, node->decl.type, child_prefix_len, false);
            }
            ast_print_tree(ctx, node->decl.value, child_prefix_len, true);
        } break;

        case Ast_Identifier: {
            Buffer name = string_pool_get_string(&ctx->string_pool, node->identifier.name);
            printf("identifier: %.*s\n", (int)name.len, name.bytes);
        } break;

        case Ast_FnType: {
            printf("fn_type %d -> %d\n", node->fn_type.arg_count, node->fn_type.ret_count);
            for (u32 i = 0; i < node->fn_type.arg_count; i += 1) {
                AstFnParam *arg_node = node->fn_type.args + i;
                ast_print_param(ctx, arg_node, child_prefix_len, false, true);
            }

            for (u32 i = 0; i < node->fn_type.ret_count; i += 1) {
                AstFnParam *ret_node = node->fn_type.rets + i;
                ast_print_param(ctx, ret_node, child_prefix_len, i == node->fn_type.ret_count - 1,
                                false);
            }
        } break;

        case Ast_Ret: {
            printf("return\n");
            for (u32 i = 0; i < node->ret.value_count; i += 1) {
                ast_print_tree(ctx, node->ret.values[i], child_prefix_len,
                               i == node->ret.value_count - 1);
            }
        } break;

        case Ast_PrefixOp: {
            printf("prefix_op: ");
            print_operator(node->prefix_op.op);
            printf("\n");
            ast_print_tree(ctx, node->prefix_op.expr, child_prefix_len, true);
        } break;

        case Ast_InfixOp: {
            printf("infix_op: ");
            print_operator(node->infix_op.op);
            printf("\n");
            ast_print_tree(ctx, node->infix_op.lhs, child_prefix_len, false);
            ast_print_tree(ctx, node->infix_op.rhs, child_prefix_len, true);
        } break;

        case Ast_Assign: {
            printf("assignment\n");
            ast_print_tree(ctx, node->assign.lhs, child_prefix_len, false);
            ast_print_tree(ctx, node->assign.rhs, child_prefix_len, true);
        } break;

        case Ast_FnLit: {
            printf("fn_lit\n");
            AstNode type_node = {
                .pos = node->pos,
                .type = Ast_FnType,
                .fn_type = node->fn_lit.type,
            };
            ast_print_tree(ctx, &type_node, child_prefix_len, false);

            for (u32 i = 0; i < node->fn_lit.body.count; i += 1) {
                AstNode *stmt = node->fn_lit.body.stmts[i];
                ast_print_tree(ctx, stmt, child_prefix_len, i == node->fn_lit.body.count - 1);
            }
        } break;

        case Ast_BoolLit: {
            printf("bool_lit: %d\n", node->bool_lit);
        } break;

        case Ast_NumLit: {
            printf("num_lit: %li\n", node->num_lit);
        } break;

        case Ast_UndefLit: {
            printf("undef_lit\n");
        } break;
    }
}
