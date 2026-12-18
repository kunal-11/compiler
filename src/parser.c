internal void
parser_collector_push(ParserState *state, Buffer buf) {
    grow_list_write(&state->collector, state->collect_len, buf);
    state->collect_len += buf.len;
}

internal void
parser_collector_pop(ParserState *state, Buffer buf) {
    u8 *src = grow_list_read(&state->collector, state->collect_len - buf.len, buf.len);
    memcopy(buf.bytes, src, buf.len);
    state->collect_len -= buf.len;
}

internal Token
parser_peek_token(ParserState *state, u32 peek_i) {
    debug_assert(peek_i < PARSER_LOOKAHEAD, STR_LIT("parser: lookahead out of range"));
    if (!state->token_filled[peek_i]) {
        u32 lex_pos = state->file_cursor;
        if (peek_i > 0) {
            Token prev_token = parser_peek_token(state, peek_i - 1);
            lex_pos = prev_token.end;
        }
        state->token[peek_i] = lexer_lex_token(state->file->contents, lex_pos);
        state->token_filled[peek_i] = true;
    }
    return state->token[peek_i];
}

internal void
parser_advance_token(ParserState *state) {
    Token token = parser_peek_token(state, 0);
    state->file_cursor = token.end;
    for (u32 i = 1; i < PARSER_LOOKAHEAD; i += 1) {
        state->token[i - 1] = state->token[i];
        state->token_filled[i - 1] = state->token_filled[i];
    }
    state->token_filled[PARSER_LOOKAHEAD - 1] = false;
}

internal bool
parser_expect_token(ParserState *state, TokenType token_type) {
    bool result = true;
    Token token = parser_peek_token(state, 0);
    if (token.type != token_type) {
        Message msg = {
            .file = state->file,
            .offset = token.begin,
            .severity = Severity_Error,
            .type = Message_UnexpectedToken,
            .expected_token = token_type,
        };
        compiler_add_message(state->ctx, msg);
        result = false;
    } else {
        parser_advance_token(state);
    }
    return result;
}

internal AstNode *
parser_alloc_node(ParserState *state, AstNode node) {
    AstNode *result = arena_push_struct(&state->file->arena, AstNode);
    *result = node;
    return result;
}

internal void
parser_recover(ParserState *state, bool consume_end) {
    u32 scope_count = 0;
    bool consume = true;
    while (consume) {
        switch (parser_peek_token(state, 0).type) {
            case Token_OpenBrace: {
                scope_count += 1;
                parser_advance_token(state);
            } break;

            case Token_CloseBrace: {
                if (scope_count > 0) {
                    scope_count -= 1;
                    parser_advance_token(state);
                } else {
                    consume = false;
                }
            } break;

            case Token_Semicolon: {
                if (scope_count == 0) {
                    consume = false;
                } else {
                    parser_advance_token(state);
                }
            } break;

            case Token_Eof: {
                consume = false;
            } break;

            default: {
                parser_advance_token(state);
            } break;
        }
    }

    if (consume_end) {
        parser_advance_token(state);
    }
}

internal AstNode *
parser_parse_expr(ParserState *state, u32 binding_power, bool is_type);

#define MIN_BINDING_POWER 0

internal AstNode *
parser_parse_decl(ParserState *state) {
    Token identifier = parser_peek_token(state, 0);
    if (!parser_expect_token(state, Token_Identifier)) {
        return AST_POISON;
    }

    if (!parser_expect_token(state, Token_Colon)) {
        return AST_POISON;
    }

    Token assign = parser_peek_token(state, 0);
    AstNode *type = AST_NULL;
    if (assign.type != Token_Equals && assign.type != Token_Colon) {
        type = parser_parse_expr(state, MIN_BINDING_POWER, true);
        if (type == AST_POISON) {
            return AST_POISON;
        }
    }

    AstNodeType decl_type;
    assign = parser_peek_token(state, 0);
    switch (assign.type) {
        case Token_Equals: {
            decl_type = Ast_VarDecl;
        } break;

        case Token_Colon: {
            decl_type = Ast_ConstDecl;
        } break;

        default: {
            Message msg = {
                .file = state->file,
                .offset = assign.begin,
                .severity = Severity_Error,
                .type = Message_DeclTypeExpected,
            };
            compiler_add_message(state->ctx, msg);
            return AST_POISON;
        } break;
    }
    parser_advance_token(state);
    AstNode *value = parser_parse_expr(state, MIN_BINDING_POWER, false);
    if (value == AST_POISON) {
        parser_recover(state, false);
    }

    Buffer name = buffer_slice(state->file->contents, identifier.begin, identifier.end);
    StringId name_id = string_pool_get_id(&state->ctx->string_pool, name);
    AstNode node = {
        .pos = identifier.begin,
        .type = decl_type,
        .decl = {.name = name_id, .type = type, .value = value},
    };
    return parser_alloc_node(state, node);
}

internal AstNode *
parser_parse_return(ParserState *state) {
    AstNode *result = AST_POISON;
    usize collect_marker = state->collect_len;
    Token token = parser_peek_token(state, 0);
    parser_advance_token(state);

    u32 expr_count = 0;
    while (parser_peek_token(state, 0).type != Token_Semicolon) {
        AstNode *expr = parser_parse_expr(state, MIN_BINDING_POWER, false);
        if (expr == AST_POISON) {
            goto cleanup;
        }

        parser_collector_push(state, to_buffer(&expr));
        expr_count += 1;
        if (parser_peek_token(state, 0).type == Token_Comma) {
            parser_advance_token(state);
        } else {
            break;
        }
    }
    AstRet ret = {
        .values = arena_push_array(&state->file->arena, AstNode *, expr_count),
        .value_count = expr_count,
    };
    parser_collector_pop(state, array_to_buffer(ret.values, expr_count));
    debug_assert(state->collect_len == collect_marker, STR_LIT("parser: collect len invalid"));

    AstNode node = {
        .pos = token.begin,
        .type = Ast_Ret,
        .ret = ret,
    };
    result = parser_alloc_node(state, node);

cleanup:
    state->collect_len = collect_marker;
    return result;
}

internal AstNode *
parser_parse_statement(ParserState *state) {
    AstNode *result;
    switch (parser_peek_token(state, 0).type) {
        case Token_KeyReturn: {
            result = parser_parse_return(state);
        } break;

        case Token_Identifier:
            if (parser_peek_token(state, 1).type == Token_Colon) {
                result = parser_parse_decl(state);
                break;
            }
            __attribute__((fallthrough));

        default: {
            result = parser_parse_expr(state, MIN_BINDING_POWER, false);
            if (result != AST_POISON && parser_peek_token(state, 0).type == Token_Equals) {
                Token token_eq = parser_peek_token(state, 0);
                parser_advance_token(state);

                AstNode *rhs = parser_parse_expr(state, MIN_BINDING_POWER, false);
                if (rhs != AST_POISON) {
                    AstNode assign_node = {
                        .pos = token_eq.begin,
                        .type = Ast_Assign,
                        .assign = {.lhs = result, .rhs = rhs},
                    };
                    result = parser_alloc_node(state, assign_node);
                } else {
                    result = AST_POISON;
                }
            }
        } break;
    }

    if (result == AST_POISON) {
        parser_recover(state, false);
    }
    parser_expect_token(state, Token_Semicolon);
    return result;
}

internal bool
parser_parse_block(ParserState *state, AstBlock *out) {
    bool result = false;
    usize collect_marker = state->collect_len;

    bool block_end = false;
    u32 stmt_count = 0;
    if (!parser_expect_token(state, Token_OpenBrace)) {
        goto cleanup;
    }
    while (!block_end) {
        switch (parser_peek_token(state, 0).type) {
            case Token_CloseBrace:
            case Token_Eof: {
                block_end = true;
            } break;

            default: {
                AstNode *stmt = parser_parse_statement(state);
                parser_collector_push(state, to_buffer(&stmt));
                stmt_count += 1;
            } break;
        }
    }
    if (!parser_expect_token(state, Token_CloseBrace)) {
        goto cleanup;
    }

    out->stmts = arena_push_array(&state->file->arena, AstNode *, stmt_count);
    out->count = stmt_count;
    parser_collector_pop(state, array_to_buffer(out->stmts, out->count));
    debug_assert(state->collect_len == collect_marker, STR_LIT("parser: collect len invalid"));

    result = true;
cleanup:
    state->collect_len = collect_marker;
    return result;
}

typedef struct {
    AstFnParam *params;
    u32 count;
} ParserParams;

internal bool
parser_parse_params(ParserState *state, ParserParams *out) {
    bool result = false;
    usize collect_marker = state->collect_len;

    u32 param_count = 0;
    if (!parser_expect_token(state, Token_OpenParen)) {
        goto cleanup;
    }
    while (parser_peek_token(state, 0).type != Token_CloseParen) {
        StringId name_id = STRING_NULL;
        if (parser_peek_token(state, 0).type == Token_Identifier &&
            parser_peek_token(state, 1).type == Token_Colon) {

            Token ident_token = parser_peek_token(state, 0);
            parser_advance_token(state);
            parser_advance_token(state);

            Buffer name = buffer_slice(state->file->contents, ident_token.begin, ident_token.end);
            name_id = string_pool_get_id(&state->ctx->string_pool, name);
        }

        AstNode *type = parser_parse_expr(state, MIN_BINDING_POWER, true);
        if (type == AST_POISON) {
            // TODO: try to recover to next param
            goto cleanup;
        }
        AstFnParam param = {
            .name = name_id,
            .type = type,
        };
        parser_collector_push(state, to_buffer(&param));
        param_count += 1;

        if (parser_peek_token(state, 0).type == Token_Comma) {
            parser_advance_token(state);
        } else {
            break;
        }
    }
    if (!parser_expect_token(state, Token_CloseParen)) {
        goto cleanup;
    }

    out->params = arena_push_array(&state->file->arena, AstFnParam, param_count);
    out->count = param_count;
    parser_collector_pop(state, array_to_buffer(out->params, param_count));
    debug_assert(state->collect_len == collect_marker, STR_LIT("parser: collect len invalid"));

    result = true;
cleanup:
    state->collect_len = collect_marker;
    return result;
}

internal AstNode *
parser_parse_fn_type_or_lit(ParserState *state, bool is_type) {
    Token fn_key = parser_peek_token(state, 0);
    debug_assert(fn_key.type == Token_KeyFn, STR_LIT("parser: fn key expected"));
    parser_advance_token(state);

    ParserParams args;
    if (!parser_parse_params(state, &args)) {
        return AST_POISON;
    }

    AstFnType fn_type = {
        .args = args.params,
        .arg_count = args.count,
    };
    if (parser_peek_token(state, 0).type == Token_OpenParen) {
        Token paren_token = parser_peek_token(state, 0);
        ParserParams rets;
        if (!parser_parse_params(state, &rets)) {
            return AST_POISON;
        }
        if (rets.count == 0) {
            Message msg = {
                .file = state->file,
                .offset = paren_token.begin,
                .severity = Severity_Error,
                .type = Message_ParenListReturnEmpty,
            };
            compiler_add_message(state->ctx, msg);
            return AST_POISON;
        }
        fn_type.rets = rets.params;
        fn_type.ret_count = rets.count;
    } else {
        AstNode *ret_type = parser_parse_expr(state, MIN_BINDING_POWER, true);
        if (ret_type == AST_POISON) {
            return AST_POISON;
        }
        fn_type.ret_count = 1;
        fn_type.rets = arena_push_struct(&state->file->arena, AstFnParam);
        fn_type.rets->name = STRING_NULL;
        fn_type.rets->type = ret_type;
    }

    AstNode node;
    if (!is_type && parser_peek_token(state, 0).type == Token_OpenBrace) {
        AstBlock body;
        if (!parser_parse_block(state, &body)) {
            return AST_POISON;
        }
        node = (AstNode){
            .pos = fn_key.begin,
            .type = Ast_FnLit,
            .fn_lit = {.type = fn_type, .body = body},
        };
    } else {
        node = (AstNode){
            .pos = fn_key.begin,
            .type = Ast_FnType,
            .fn_type = fn_type,
        };
    }
    return parser_alloc_node(state, node);
}

// TODO: handle floats, exponents, bases etc...
internal AstNode *
parser_parse_numlit(ParserState *state) {
    Token token = parser_peek_token(state, 0);
    parser_advance_token(state);

    Buffer buf = buffer_slice(state->file->contents, token.begin, token.end);
    u64 num = 0;
    for (usize i = 0; i < buf.len; i += 1) {
        if (buf.bytes[i] == '_') {
            continue;
        }

        if (buf.bytes[i] < '0' || buf.bytes[i] > '9') {
            Message message = {
                .file = state->file,
                .offset = token.begin,
                .severity = Severity_Error,
                .type = Message_MalformedNumLit,
            };
            compiler_add_message(state->ctx, message);
            return AST_POISON;
        }

        num *= 10;
        num += buf.bytes[i] - '0';
    }

    AstNode node = {
        .pos = token.begin,
        .type = Ast_NumLit,
        .num_lit = num,
    };
    return parser_alloc_node(state, node);
}

internal u32
operator_binding_power(Operator op) {
    u32 result = 0;
    switch (op) {
        case Op_Negate: {
            result = 3;
        } break;

        case Op_Mul:
        case Op_Div:
        case Op_Mod: {
            result = 2;
        } break;

        case Op_Add:
        case Op_Subtract: {
            result = 1;
        } break;

        case Op_Invalid: {
            result = 0;
        } break;
    }
    return result;
}

internal AstNode *
parser_parse_expr(ParserState *state, u32 parent_binding_pow, bool is_type) {
    AstNode *result;
    Token token = parser_peek_token(state, 0);
    switch (token.type) {
        case Token_Identifier: {
            parser_advance_token(state);
            Buffer name = buffer_slice(state->file->contents, token.begin, token.end);
            StringId name_id = string_pool_get_id(&state->ctx->string_pool, name);
            AstNode node = {
                .pos = token.begin,
                .type = Ast_Identifier,
                .identifier = {.name = name_id},
            };
            result = parser_alloc_node(state, node);
        } break;

        case Token_KeyFn: {
            result = parser_parse_fn_type_or_lit(state, is_type);
        } break;

        case Token_NumLit: {
            result = parser_parse_numlit(state);
        } break;

        case Token_KeyFalse:
        case Token_KeyTrue: {
            parser_advance_token(state);
            bool value = token.type == Token_KeyTrue ? true : false;
            AstNode node = {
                .pos = token.begin,
                .type = Ast_BoolLit,
                .bool_lit = value,
            };
            result = parser_alloc_node(state, node);
        } break;

        case Token_KeyUndefined: {
            parser_advance_token(state);
            AstNode node = {
                .pos = token.begin,
                .type = Ast_UndefLit,
            };
            result = parser_alloc_node(state, node);
        } break;

        // prefix ops
        case Token_Minus: {
            parser_advance_token(state);
            Operator op = Op_Invalid;
            switch (token.type) {
                case Token_Minus: {
                    op = Op_Negate;
                } break;

                default:
                    UNREACHABLE;
            }

            u32 binding_power = operator_binding_power(op);
            AstNode *value = parser_parse_expr(state, binding_power, is_type);
            if (value == AST_POISON) {
                return AST_POISON;
            }

            AstNode node = {
                .pos = token.begin,
                .type = Ast_PrefixOp,
                .prefix_op = {.op = op, .expr = value},
            };
            result = parser_alloc_node(state, node);
        } break;

        default: {
            Message msg = {
                .file = state->file,
                .offset = token.begin,
                .severity = Severity_Error,
                .type = Message_ExpectedExpr,
            };
            compiler_add_message(state->ctx, msg);
            return AST_POISON;
        } break;
    }

    // TODO: maybe restrict some ops in type mode
    while (true) {
        Token op_token = parser_peek_token(state, 0);
        Operator op;
        switch (op_token.type) {
            case Token_Plus: {
                op = Op_Add;
            } break;

            case Token_Minus: {
                op = Op_Subtract;
            } break;

            case Token_Mul: {
                op = Op_Mul;
            } break;

            case Token_Div: {
                op = Op_Div;
            } break;

            case Token_Mod: {
                op = Op_Mod;
            } break;

            default: {
                op = Op_Invalid;
            } break;
        }
        u32 binding_power = operator_binding_power(op);
        if (binding_power <= parent_binding_pow) {
            break;
        }
        parser_advance_token(state);

        switch (op) {
            case Op_Add:
            case Op_Subtract:
            case Op_Mul:
            case Op_Div:
            case Op_Mod: {
                AstNode *rhs = parser_parse_expr(state, binding_power, is_type);
                if (rhs == AST_POISON) {
                    return AST_POISON;
                }
                AstNode infix_node = {
                    .pos = op_token.begin,
                    .type = Ast_InfixOp,
                    .infix_op = {.op = op, .lhs = result, .rhs = rhs},
                };
                result = parser_alloc_node(state, infix_node);
            } break;

                // TODO: handle postfix ops

            case Op_Invalid:
            case Op_Negate:
                UNREACHABLE;
        }
    }
    return result;
}

internal AstNode *
parser_parse_toplevel(ParserState *state) {
    if (parser_peek_token(state, 0).type == Token_Eof) {
        return AST_NULL;
    }

    AstNode *result = parser_parse_decl(state);
    if (result == AST_POISON) {
        parser_recover(state, true);
    } else {
        parser_expect_token(state, Token_Semicolon);
    }
    debug_assert(result != AST_NULL, STR_LIT("parser: top level null"));
    return result;
}

internal ParserState
parser_state_init(Compilation *ctx, File *file) {
    ParserState state = {
        .ctx = ctx,
        .file = file,
        .file_cursor = 0,
        .token_filled = {false, false},
    };
    return state;
}

internal void
parser_state_deinit(ParserState *state) {
    grow_list_deinit(&state->collector);
}
