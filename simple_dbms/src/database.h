#ifndef DATABASE_H
#define DATABASE_H

struct ColumnValue {
    char value[256];
};

struct Row {
    ColumnValue* columns;
    int columnCount;
    int pk;
};

struct Table {
    char name[50];
    Row* rows;
    int rowCount;
    int columnCount;
    char** columnNames;
};

struct QueryResult {
    Row* rows;
    int rowCount;
    int columnCount;
    char** columnNames;
};

int initializeDatabase(const char* configFile);
int executeQuery(const char* query);
void cleanupDatabase();

#endif
