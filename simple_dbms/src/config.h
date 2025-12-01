#ifndef CONFIG_H
#define CONFIG_H

struct DatabaseConfig {
    char name[100];
    int tuplesLimit;
    char tableNames[10][50];
    char columnNames[10][10][50];
    int tableCount;
    int columnCounts[10];
};

int parseConfig(const char* filename, DatabaseConfig* config);
void processColumnArray(char* line, DatabaseConfig* config, int currentTable);

#endif
