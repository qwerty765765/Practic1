#ifndef SQL_PARSER_H
#define SQL_PARSER_H

enum TokenType {
    TOKEN_SELECT,
    TOKEN_FROM,
    TOKEN_WHERE,
    TOKEN_INSERT,
    TOKEN_INTO,
    TOKEN_VALUES,
    TOKEN_DELETE,
    TOKEN_IDENTIFIER,
    TOKEN_STRING,
    TOKEN_OPERATOR,
    TOKEN_EOF
};

struct Token {
    TokenType type;
    char value[256];
};

struct SelectQuery {
    char tables[10][50];
    char columns[10][100];
    char columnNames[10][100];
    char whereCondition[500];
    int tableCount;
    int columnCount;
};

struct InsertQuery {
    char tableName[50];
    char values[10][256];
    int valueCount;
};

struct DeleteQuery {
    char tableName[50];
    char whereCondition[500];
};

int parseSQL(const char* query, void* queryStruct);

#endif
