internal bool
lexer_is_whitespace(u8 byte) {
    return byte == ' ' || byte == '\n' || byte == '\r' || byte == '\t';
}

internal bool
lexer_is_alphanum(u8 byte) {
    return (byte >= 'a' && byte <= 'z') || (byte >= 'A' && byte <= 'Z') ||
           (byte >= '0' && byte <= '9') || byte == '_';
}

internal Token
lexer_fixed_token(TokenType type, u32 at, u32 len) {
    return (Token){.type = type, .begin = at, .end = at + len};
}

internal Token
lexer_parse_word(Buffer contents, u32 begin) {
    u32 end = begin;
    while (end < contents.len && lexer_is_alphanum(contents.bytes[end])) {
        end += 1;
    }

    TokenType type = Token_Invalid;
    Buffer word = buffer_slice(contents, begin, end);
    if (buffer_eql(word, STR_LIT("fn"))) {
        type = Token_KeyFn;
    } else if (buffer_eql(word, STR_LIT("return"))) {
        type = Token_KeyReturn;
    } else if (buffer_eql(word, STR_LIT("true"))) {
        type = Token_KeyTrue;
    } else if (buffer_eql(word, STR_LIT("false"))) {
        type = Token_KeyFalse;
    } else if (buffer_eql(word, STR_LIT("undefined"))) {
        type = Token_KeyUndefined;
    } else {
        type = Token_Identifier;
    }
    return (Token){.type = type, .begin = begin, .end = end};
}

internal Token
lexer_parse_numlit(Buffer contents, u32 begin) {
    u32 end = begin;
    while (end < contents.len) {
        u8 byte = contents.bytes[end];
        if (!lexer_is_alphanum(byte) && byte != '.') {
            break;
        }
        end += 1;
    }
    return (Token){.type = Token_NumLit, .begin = begin, .end = end};
}

internal Token
lexer_lex_token(Buffer contents, u32 pos) {
    u32 i = pos;
    while (i < contents.len) {
        u8 byte = contents.bytes[i];
        if ((byte >= 'a' && byte <= 'z') || (byte >= 'A' && byte <= 'Z') || byte == '_') {
            return lexer_parse_word(contents, i);
        } else if (byte >= '0' && byte <= '9') {
            return lexer_parse_numlit(contents, i);
        } else if (byte == ';') {
            return lexer_fixed_token(Token_Semicolon, i, 1);
        } else if (byte == ',') {
            return lexer_fixed_token(Token_Comma, i, 1);
        } else if (byte == ':') {
            return lexer_fixed_token(Token_Colon, i, 1);
        } else if (byte == '=') {
            return lexer_fixed_token(Token_Equals, i, 1);
        } else if (byte == '+') {
            return lexer_fixed_token(Token_Plus, i, 1);
        } else if (byte == '-') {
            return lexer_fixed_token(Token_Minus, i, 1);
        } else if (byte == '*') {
            return lexer_fixed_token(Token_Mul, i, 1);
        } else if (byte == '/') {
            return lexer_fixed_token(Token_Div, i, 1);
        } else if (byte == '%') {
            return lexer_fixed_token(Token_Mod, i, 1);
        } else if (byte == '{') {
            return lexer_fixed_token(Token_OpenBrace, i, 1);
        } else if (byte == '}') {
            return lexer_fixed_token(Token_CloseBrace, i, 1);
        } else if (byte == '(') {
            return lexer_fixed_token(Token_OpenParen, i, 1);
        } else if (byte == ')') {
            return lexer_fixed_token(Token_CloseParen, i, 1);
        } else if (lexer_is_whitespace(byte)) {
        } else {
            return lexer_fixed_token(Token_Invalid, i, 1);
        }
        i += 1;
    }
    return (Token){.type = Token_Eof, .begin = (u32)contents.len, .end = (u32)contents.len};
}
