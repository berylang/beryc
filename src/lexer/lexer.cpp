/*

    Lexer Class

    actual implementation of the Lexer class.
    it includes - 
        1. keyword hashmap, which is checked by scanIdentifierOrKeyword() -> checkKeyword()
        2. Scanner, implemented by maximal munch method.

*/

#include "lexer.h"
#include <unordered_map>
#include <stdexcept>
#include "../common/utf8.h"
#include <iostream>


static std::unordered_map<std::string, TokenType> keywords = {

    // @types
    {"int", TokenType::TOKEN_INT},
    {"float", TokenType::TOKEN_FLOAT},
    {"bigint", TokenType::TOKEN_BIGINT},
    {"double", TokenType::TOKEN_DOUBLE},
    {"bool", TokenType::TOKEN_BOOL},
    {"char", TokenType::TOKEN_CHAR},
    {"string", TokenType::TOKEN_STRING},

    {"stack", TokenType::TOKEN_BUILTIN_TYPE},
    {"queue", TokenType::TOKEN_BUILTIN_TYPE},

    {"linkedlist", TokenType::TOKEN_BUILTIN_TYPE},
    // @blocks
    {"run", TokenType::TOKEN_RUN},

    // @literals
    {"true", TokenType::TOKEN_TRUE},
    {"false", TokenType::TOKEN_FALSE},
    {"null", TokenType::TOKEN_NULL},

    // @conditionals
    {"if", TokenType::TOKEN_IF},
    {"else", TokenType::TOKEN_ELSE},
    {"switch",TokenType::TOKEN_SWITCH},
    {"case",TokenType::TOKEN_CASE},
    {"default",TokenType::TOKEN_DEFAULT},
    
    // @controlflow
    {"break",TokenType::TOKEN_BREAK},
    {"continue", TokenType::TOKEN_CONTINUE},
    {"pass", TokenType::TOKEN_PASS},

    // @loops
    {"while", TokenType::TOKEN_WHILE},
    {"do", TokenType::TOKEN_DOWHILE},
    {"for", TokenType::TOKEN_FOR},
    {"in", TokenType::TOKEN_IN},

    // @functions
    {"func", TokenType::TOKEN_FUNC},
    {"return", TokenType::TOKEN_RETURN},

    // @special keywords
    {"enum", TokenType::TOKEN_ENUM},
    {"import", TokenType::TOKEN_IMPORT}, 
    {"extern", TokenType::TOKEN_EXTERN},
    {"const", TokenType::TOKEN_CONST},
    {"delete", TokenType::TOKEN_DELETE},
    
    // @object oriented programming
    {"class", TokenType::TOKEN_CLASS},
    {"attributes", TokenType::TOKEN_ATTRIBUTES},
    {"methods", TokenType::TOKEN_METHODS},
    {"new", TokenType::TOKEN_NEW},
    {"ref", TokenType::TOKEN_REF},
    {"public", TokenType::TOKEN_PUBLIC},
    {"private", TokenType::TOKEN_PRIVATE},
    {"protected", TokenType::TOKEN_PROTECTED},
    {"super", TokenType::TOKEN_SUPER},
};

Lexer::Lexer(const std::string& source, DiagnosticEngine& diag)
    : source(source), current(0), line(1), col(1), startColumn(1), startLine(1), startOffset(0), diag(diag) {}

std::vector<Token> Lexer::tokanize() {
    validateSource();
    while (!isAtEnd()) {
        skipWhitespaces();
        if (!isAtEnd()) scanToken();
    }
    tokens.push_back({TokenType::TOKEN_EOF, "", line, col, 1});

    // it goes to parser next. vector of tokens.
    return tokens;
}

void Lexer::scanToken() {
    startColumn = col;
    startLine = line;
    startOffset = current;
    if (isNonAscii(peek())) {
        scanNonAscii();
        return;
    }
    char c = advance();

    if (isAlpha(c)) {
        scanIdentifierOrKeyword();
        return;
    }

    if (isDigit(c)) {
        scanNumber();
        return;
    }
    switch(c) {
        case '=' : 
            if(peek()=='='){
                advance();
                emit(TokenType::TOKEN_EQUAL_EQUAL,"==");
                return;
            }
            emit(TokenType::TOKEN_EQUAL, "=");
            return;
        case ';': 
            emit(TokenType::TOKEN_SEMICOLON, ";");
            return;
        case '{':
            emit(TokenType::TOKEN_LBRACE, "{");
            return;//change pushback to emit
        case '}':
            emit(TokenType::TOKEN_RBRACE, "}");
            return;
        case ',':
            emit(TokenType::TOKEN_COMMA, ",");
            return;
        case '[':
            emit(TokenType::TOKEN_LBRACKET, "[");
            return;
        case ']':
            emit(TokenType::TOKEN_RBRACKET, "]");
            return;
        case '\'':
            scanCharLit();
            return;
        case '"':
            scanStringLit();
            return;
        case '*':
            if(peek()=='='){
                advance();
                emit(TokenType::TOKEN_MUL_ASSIGN, "*=");
            }
            else if(peek() == '*'){
                if(peekNext()== '='){
                    advance();
                    advance();
                    emit(TokenType::TOKEN_DSTAR_ASSIGN, "**=");
                    return; 
                }else{
                    advance();
                    emit(TokenType::TOKEN_POWER, "**");
                return;
                }
            }
            else{
                emit(TokenType::TOKEN_STAR, "*");
            }
            return;
        case '/':
            if(peek()=='='){
                    advance();
                    emit(TokenType::TOKEN_DIV_ASSIGN, "/=");
            }else{
                emit(TokenType::TOKEN_FSLASH, "/");
                }
                return;
        case '%':
            if(peek()=='='){
                advance();
                emit(TokenType::TOKEN_MODULE_ASSIGN,"%=");
            }else{
            emit(TokenType::TOKEN_PERCENT, "%");
            }
            return;
        
        case '-':
            if(peek()=='-'){
                if(peekNext()=='-'){ 
                    advance();
                    advance();
                    skipComments(false);
                    return;
                }
                else if(peekNext()=='!'){ 
                    advance();
                    advance();
                    skipComments(true);
                    return;
                }
                else{
                    advance();
                    emit(TokenType::TOKEN_DEC, "--");
                    return;
                }
            }
            else if(peek()=='='){
                advance();
                emit(TokenType::TOKEN_SUB_ASSIGN,"-=");
                return;
            }
            else if(peek()=='>'){
                advance();
                emit(TokenType::TOKEN_ARROW, "->");
                return;
            }
            else{
                emit(TokenType::TOKEN_MINUS, "-");
                return;
            }
            return;
        case '+':
           if(peek()=='+'){
                advance();
                emit(TokenType::TOKEN_INC, "++");
                return;
            }
            else if(peek()=='='){
                advance();
                emit(TokenType::TOKEN_ADD_ASSIGN,"+=");
                return;
            }
            else{
                emit(TokenType::TOKEN_PLUS, "+");
                return;
            }
            return;
        case '~':
            emit(TokenType::TOKEN_TILDE, "~");
            return;
        case '!':
            if(peek()=='='){
                advance();
                emit(TokenType::TOKEN_NOT_EQUAL, "!=");
                return;
            }
            else if(peek()=='>' && peekNext()=='<'){
                advance();
                advance();
                emit(TokenType::TOKEN_NOT_BETWEEN, "!><");
                return;
            }
            else{
                emit(TokenType::TOKEN_BANG, "!");
                return;
            }
            return;
        case '(':
            emit(TokenType::TOKEN_LPARAN, "(");
            return;
        case ')':
            emit(TokenType::TOKEN_RPARAN, ")");
            return;
        case '<':
            if(peek()=='<'){
                if(peekNext()=='='){
                    advance();
                    advance();
                emit(TokenType::TOKEN_LSHIFT_ASSIGN, "<<=");
                return;
                }else{
                advance();
                emit(TokenType::TOKEN_LSHIFT, "<<");
                return;
                }
            }
            else if(peek()=='='){
                advance();
                emit(TokenType::TOKEN_LTEQUAL, "<=");
                return;
            }
            else{
               emit(TokenType::TOKEN_LTHAN, "<");
                return;
            }
            return;
        case '>':
            if(peek()=='>'){
                if(peekNext()=='='){
                    advance();
                    advance();
                    emit(TokenType::TOKEN_RSHIFT_ASSIGN, ">>=");
                    return;
                }else{
                advance();
                emit(TokenType::TOKEN_RSHIFT, ">>");
                }
                return;
            }
            else if(peek()=='<'){
                advance();
                emit(TokenType::TOKEN_BETWEEN, "><");
                return;
            }
            else if(peek()=='='){
                advance();
                emit(TokenType::TOKEN_GTEQUAL, ">=");
                return;
            }
            else{
                emit(TokenType::TOKEN_GTHAN, ">");
                return;
            }
            return;
        case '^':
            if(peek()=='='){
                advance();
                emit(TokenType::TOKEN_XOR_ASSIGN, "^=");
                return;
            }else{
            emit(TokenType::TOKEN_CARET, "^");
            }
            return;
        case '#':
            emit(TokenType::TOKEN_HASH, "#");
            return;
        case '&':
            if(peek()=='='){
                advance();
                emit(TokenType::TOKEN_AND_ASSIGN, "&=");
                return;
            }
            else if(peek()=='&'){
                advance();
                emit(TokenType::TOKEN_AND, "&&");
                return;
            }else{
            emit(TokenType::TOKEN_AMPERSAND, "&");
            }
            return;
        case '|':
            if(peek()=='='){
                advance();
                emit(TokenType::TOKEN_OR_ASSIGN, "|=");
                return;
            }
            else if(peek()=='|'){
                advance();
                emit(TokenType::TOKEN_OR, "||");
                return;
            }else{
            emit(TokenType::TOKEN_PIPE, "|");
            }
            return;
        case ':':
            if(peek()==':'){
                advance();
                emit(TokenType::TOKEN_DCOLON, "::");
                return;
            }else{
                emit(TokenType::TOKEN_COLON, ":");
                return;
            }
        case '?':
            emit(TokenType::TOKEN_QUESTION, "?");
            return;
        case '.':
            if (peek() == '.') {
                advance();
                emit(TokenType::TOKEN_RANGE, "..");
                return;
            }
            emit(TokenType::TOKEN_DOT, ".");
            return;
        }
        
}
/*

scanNumber() scans both integers and floating point numbers.

10 is valid integer
10.2 is valid floating point

10. is invalid
.10 is invalid

*/
void Lexer::scanNumber() {
    int start = current - 1;

    if (source[start] == '0' && !isAtEnd() && (peek() == 'x' || peek() == 'X' || peek() == 'b' || peek() == 'B' || peek() == 'o' || peek() == 'O')) {
        char prefix = peek();
        advance();
        int base = 10;
        std::string noDigitsCode, badDigitCode;
        int digitsStart = current;

        if (prefix == 'x' || prefix == 'X') {
            base = 16; 
            noDigitsCode = "ERROR110"; 
            badDigitCode = "ERROR113";
            while (!isAtEnd() && isHexDigit(peek())) advance();
        } else if (prefix == 'b' || prefix == 'B') {
            base = 2;  
            noDigitsCode = "ERROR111"; 
            badDigitCode = "ERROR114";
            while (!isAtEnd() && isBinaryDigit(peek())) advance();
        } else {
            base = 8;  
            noDigitsCode = "ERROR112"; 
            badDigitCode = "ERROR115";
            while (!isAtEnd() && isOctetDigit(peek())) advance();
        }

        if (current == digitsStart) {
            std::string full = source.substr(start, current - start);
            diag.report(noDigitsCode, startLine, startColumn, (int)full.size(), full);
            emit(TokenType::TOKEN_INT_LIT, "0");
            return;
        }
        if (!isAtEnd() && isAlphaNumeric(peek())) {
            std::string bad(1, peek());
            diag.report(badDigitCode, line, col, 1, bad);
            advance();
        }
        std::string digits = source.substr(digitsStart, current - digitsStart);
        try {
            unsigned long long value = std::stoull(digits, nullptr, base);
            emit(TokenType::TOKEN_INT_LIT, std::to_string(value));
        } catch (const std::out_of_range&) {
            std::string full = source.substr(start, current - start);
            diag.report("ERROR117", startLine, startColumn, (int)full.size(), full);
            emit(TokenType::TOKEN_INT_LIT, "0");
        }
        return;
    }
    while (!isAtEnd() && isDigit(peek())) advance();

    bool isDecimal = false;
    if (!isAtEnd() && peek() == '.' && isDigit(peekNext())) {
        isDecimal = true;
        advance();
        while (!isAtEnd() && isDigit(peek())) advance();
    }

    if (!isAtEnd() && (peek() == 'e' || peek() == 'E')) {
        int off = 1;
        if (current + off < (int)source.size() && (source[current + off] == '+' || source[current + off] == '-')) off++;
        bool hasExpDigit = (current + off < (int)source.size()) && isDigit(source[current + off]);

        if (hasExpDigit) {
            isDecimal = true;
            advance();
            if (!isAtEnd() && (peek() == '+' ||peek() =='-')) advance();
            while (!isAtEnd() && isDigit(peek())) advance();
        } else {
            std::string bad = source.substr(start, current - start + 1);
            diag.report("ERROR116", startLine, startColumn, (int)bad.size(), bad);
            advance();
            if (!isAtEnd() && (peek() == '+' || peek() == '-')) advance();
        }
    }
    std::string text = source.substr(start, current - start);
    emit(isDecimal ? TokenType::TOKEN_DECIMAL_LIT : TokenType::TOKEN_INT_LIT, text);
}

// @todo : Enhance it later for Errors
void Lexer::scanCharLit() {

    if (peek() == '\'') {
        advance();
        diag.report("ERROR100", startLine, startColumn, spanLen());
        return;
    }

    uint32_t value = 0;

    if (peek() == '\\') {
        int escLine = line, escCol = col, escOffset = current;
        advance();
        if (isAtEnd() || peek() == '\'') {
            diag.report("ERROR102", startLine, startColumn, spanLen());
            return;
        }

        char es = advance();
        if (es == 'u') {
            if (!scanUnicodeEscape(value, escLine, escCol, escOffset)) return;
        } else {
            switch (es) {
                case 'n':  value = '\n'; break;
                case 't':  value = '\t'; break;
                case 'r':  value = '\r'; break;
                case '\\': value = '\\'; break;
                case '0':  value = 0; break;
                case '"':  value = '\"'; break;
                case '\'': value = '\''; break;
                default:
                    diag.report("ERROR103", startLine, startColumn, spanLen(), std::string(1, es));
                    return;
            }
        }
    }

    else {
        if (peek() == '\n' || peek() == '\r') {
            diag.report("ERROR101", startLine, startColumn, spanLen());
            return;
        }
        value = utf8::decodeAt(source, current).codePoint;
        advanceCodePoint();
    }

    if (!isAtEnd() && peek() == '\'') {
        advance();
        emit(TokenType::TOKEN_CHAR_LIT, utf8::encode(value));
        return;
    }

    bool foundClosingQuote = false;
    while (!isAtEnd() && peek() != '\'' && peek() != '\n' && peek() != '\r') {
        advance();
    }
    if (!isAtEnd() && peek() == '\'') {
        advance();
        foundClosingQuote = true;
    }
    if (foundClosingQuote) diag.report("ERROR104", startLine, startColumn, spanLen());
    else                   diag.report("ERROR105", startLine, startColumn, spanLen());
}
void Lexer::scanStringLit() {
    std::string value = "";
    while (!isAtEnd() && peek() != '"') {
        if (peek() == '\\') {
            int escLine = line, escCol = col, escOffset = current;
            advance();
            if (isAtEnd()) return;

            char es = advance();
            if (es == 'u') {
                uint32_t codePoint = 0;
                if (scanUnicodeEscape(codePoint, escLine, escCol, escOffset)) utf8::encode(codePoint, value);
                continue;
            }
            switch (es) {
                case 'n':  value += '\n'; break;
                case 't':  value += '\t'; break;
                case 'r':  value += '\r'; break;
                case '\\': value += '\\'; break;
                case '0':  value += '\0'; break;
                case '"':  value += '\"'; break;
                case '\'': value += '\''; break;
                default:
                    diag.report("ERROR106", escLine, escCol, 2, std::string(1, es));
                    value += es;
                    break;
            }
        } else {
            value += advance();
        }
    }
    if (isAtEnd()) {
        diag.report("ERROR107", startLine, startColumn, spanLen());
        return;
    }

    advance();
    emit(TokenType::TOKEN_STRING_LIT, value);
}

void Lexer::scanIdentifierOrKeyword() {
    int start = startOffset;
    while (!isAtEnd() && isIdentifierPartHere()) advanceCodePoint();
    std::string lexeme = source.substr(start, current - start);
    emit(checkKeyword(lexeme), lexeme);
}

int Lexer::spanLen() const {
    return static_cast<int>(utf8::countCodePoints(source, startOffset, current));
}

bool Lexer::isNonAscii(char c) {
    return static_cast<unsigned char>(c) >= 0x80;
}

void Lexer::advanceCodePoint() {
    size_t length = utf8::decodeAt(source, current).length;
    for (size_t i = 0; i < length; ++i) advance();
}

bool Lexer::isIdentifierPartHere() {
    char c = peek();
    if (!isNonAscii(c)) return isAlphaNumeric(c);
    utf8::Decoded d = utf8::decodeAt(source, current);
    return d.valid && utf8::isIdentifierCodePoint(d.codePoint);
}

void Lexer::scanNonAscii() {
    utf8::Decoded d = utf8::decodeAt(source, current);
    if (d.valid && utf8::isIdentifierCodePoint(d.codePoint)) {
        scanIdentifierOrKeyword();
        return;
    }
    std::string bad = source.substr(current, d.length);
    advanceCodePoint();
    if (d.valid) diag.report("ERROR121", startLine, startColumn, 1, bad);
}

void Lexer::validateSource() {
    if (source.size() >= 3 && source.compare(0, 3, "\xEF\xBB\xBF") == 0) current = 3;

    int ln = 1;
    int column = 1;
    size_t pos = current;
    while (pos < source.size()) {
        utf8::Decoded d = utf8::decodeAt(source, pos);
        if (!d.valid) {
            diag.report("ERROR118", ln, column, 1);
            return;
        }
        if (source[pos] == '\n') {
            ln++;
            column = 1;
        } else {
            column++;
        }
        pos += d.length;
    }
}
bool Lexer::scanUnicodeEscape(uint32_t& outValue, int escLine, int escCol, int escOffset) {
    if (peek() != '{') {
        diag.report("ERROR119", escLine, escCol, current - escOffset);
        return false;
    }
    advance();
    int digitsStart = current;
    while (!isAtEnd() && isHexDigit(peek())) advance();
    int digitCount = current - digitsStart;

    if (digitCount == 0 || digitCount > 6 || isAtEnd() || peek() != '}') {
        diag.report("ERROR119", escLine, escCol, current - escOffset);
        return false;
    }
    std::string hex = source.substr(digitsStart, digitCount);
    advance();

    uint32_t cp = static_cast<uint32_t>(std::stoul(hex, nullptr, 16));
    if (!utf8::isValidScalar(cp)) {
        diag.report("ERROR120", escLine, escCol, current - escOffset, hex);
        return false;
    }
    outValue = cp;
    return true;
}

void Lexer::skipWhitespaces() {
    while (!isAtEnd()) {
        char c = peek();
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') advance();
        else break;
    }
}

void Lexer::skipComments(bool isMLC){
    if(isMLC){
        while(!isAtEnd()){
            if(peek()=='!' && peekNext()=='-'){
                advance();
                advance();
                if(peek()=='-'){
                    advance();
                    return;
                }
            }
            advance();
        }
        diag.report("ERROR108", startLine, startColumn, spanLen());
    }
    else{
        while(!isAtEnd() && peek()!='\n'){advance();}

    }
}

TokenType Lexer::checkKeyword(const std::string& lexeme) {

    // O(1) lookup in the hashmap to check keyword;
    auto it = keywords.find(lexeme); 
    if (it != keywords.end()) return it->second;
    return TokenType::TOKEN_IDENT;
}

// @helpers
bool Lexer::isAtEnd() { return current >= (int) source.size(); }
bool Lexer::isAlphaNumeric(char c) {return isAlpha(c) || isDigit(c);}
bool Lexer::isAlpha(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
    // it makes identifiers to follow -
    // [a-zA-Z_][a-zA-Z0-9_]

}
bool Lexer::isDigit(char c) {return c >= '0' && c <= '9';}

bool Lexer::isBinaryDigit(char c) { return c == '0' || c == '1'; }

bool Lexer::isOctetDigit(char c) { return c >= '0' && c <= '7'; }

bool Lexer::isHexDigit(char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');}
char Lexer::advance() {
    char c = source[current++];
    if (c == '\n') bumpLine();
    else if (!utf8::isContinuation(static_cast<unsigned char>(c))) col++;
    return c;
}
char Lexer::peek() {return source[current];}
char Lexer::peekNext() {

    // Bound check added if lexer try to perform maximal 
    // munch at the end of the file.
    if(source.size() > current + 1) 
        return source[current + 1];
    return '\0';
}

// bool Lexer::hasErrors() {return errors;}

void Lexer::emit(TokenType type, const std::string& lexeme) {
    tokens.push_back({type, lexeme, startLine, startColumn, spanLen()});
}

void Lexer::bumpLine() {
    line++;
    col = 1;
}