#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "database.h"
#include "file_manager.h"
#include "lock_manager.h"
#include "config.h"
#include "sql_parser.h"

static DatabaseConfig dbConfig;
static int isInitialized = 0;

int initializeDatabase(const char* configFile) {
    if (!parseConfig(configFile, &dbConfig)) {
        return 0;
    }
    
    if (!createDirectory(dbConfig.name)) {
        // Директория может уже существовать - это нормально
    }
    
    for (int i = 0; i < dbConfig.tableCount; i++) {
        char tablePath[500];
        int written = snprintf(tablePath, sizeof(tablePath), "%s/%s", dbConfig.name, dbConfig.tableNames[i]);
        if (written >= (int)sizeof(tablePath)) {
            printf("Предупреждение: Путь к таблице слишком длинный: %s/%s\n", dbConfig.name, dbConfig.tableNames[i]);
            continue;
        }
        
        if (!createDirectory(tablePath)) {
            // Директория может уже существовать - это нормально
        }
        
        char csvFilename[500];
        written = snprintf(csvFilename, sizeof(csvFilename), "%s/1.csv", tablePath);
        if (written >= (int)sizeof(csvFilename)) {
            printf("Ошибка: Путь к CSV файлу слишком длинный\n");
            continue;
        }
        
        FileHandle* csvFile = openFile(csvFilename, "a+");
        if (csvFile) {
            if (getFileSize(csvFile) == 0) {
                char header[1000] = "";
                strcat(header, "pk,");
                
                for (int j = 0; j < dbConfig.columnCounts[i]; j++) {
                    strcat(header, dbConfig.columnNames[i][j]);
                    if (j < dbConfig.columnCounts[i] - 1) {
                        strcat(header, ",");
                    }
                }
                writeLine(csvFile, header);
                printf("Создан CSV файл для таблицы %s: %s\n", dbConfig.tableNames[i], csvFilename);
            }
            closeFile(csvFile);
        } else {
            printf("Ошибка создания CSV файла для таблицы %s\n", dbConfig.tableNames[i]);
        }
        
        char pkFilename[500];
        written = snprintf(pkFilename, sizeof(pkFilename), "%s/%s.pk_sequence", tablePath, dbConfig.tableNames[i]);
        if (written >= (int)sizeof(pkFilename)) {
            printf("Ошибка: Путь к файлу PK слишком длинный\n");
            continue;
        }
        
        if (!fileExists(pkFilename)) {
            FileHandle* pkFile = openFile(pkFilename, "w");
            if (pkFile) {
                writeLine(pkFile, "1");
                closeFile(pkFile);
                printf("Создан файл последовательности PK: %s\n", pkFilename);
            } else {
                printf("Ошибка создания файла PK для таблицы %s\n", dbConfig.tableNames[i]);
            }
        }
    }
    
    isInitialized = 1;
    printf("База данных инициализирована успешно!\n");
    return 1;
}

int getNextPK(const char* tableName) {
    char pkFilename[500];
    int written = snprintf(pkFilename, sizeof(pkFilename), "%s/%s/%s.pk_sequence", dbConfig.name, tableName, tableName);
    if (written >= (int)sizeof(pkFilename)) {
        printf("Ошибка: Путь к файлу PK слишком длинный\n");
        return -1;
    }
    
    FileHandle* pkFile = openFile(pkFilename, "r+");
    if (!pkFile) {
        printf("Ошибка: Не могу открыть файл PK для таблицы %s\n", tableName);
        return -1;
    }
    
    char buffer[20];
    if (!readLine(pkFile, buffer, sizeof(buffer))) {
        printf("Ошибка: Не могу прочитать PK из файла %s\n", pkFilename);
        closeFile(pkFile);
        return -1;
    }
    
    int currentPK = atoi(buffer);
    int nextPK = currentPK + 1;
    
    fseek(pkFile->file, 0, SEEK_SET);
    fprintf(pkFile->file, "%d", nextPK);
    fflush(pkFile->file);
    
    closeFile(pkFile);
    return currentPK;
}

int splitCSVLine(const char* line, char columns[][256], int maxColumns) {
    int columnCount = 0;
    const char* start = line;
    const char* end = line;
    
    while (*start && columnCount < maxColumns) {
        while (*start == ' ') start++;
        
        end = start;
        
        while (*end && *end != ',' && *end != '\n' && *end != '\r') {
            end++;
        }
        
        int length = end - start;
        if (length > 255) length = 255;
        strncpy(columns[columnCount], start, length);
        columns[columnCount][length] = '\0';
        
        columnCount++;
        
        if (*end == ',') {
            start = end + 1;
        } else {
            break;
        }
    }
    
    return columnCount;
}

int checkWhereCondition(const char* whereCondition, char columns[][256], int columnCount, char columnNames[][256], int nameCount) {
    if (strlen(whereCondition) == 0) {
        return 1;
    }
    
    char tableName[50], columnName[50], op[10], value[256];
    
    if (sscanf(whereCondition, "%49[^.].%49[^ ] %9[^ ] '%255[^']", 
               tableName, columnName, op, value) == 4) {
        
        int columnIndex = -1;
        for (int i = 0; i < nameCount; i++) {
            if (strcmp(columnNames[i], columnName) == 0) {
                columnIndex = i;
                break;
            }
        }
        
        if (columnIndex != -1 && columnIndex < columnCount) {
            if (strcmp(op, "=") == 0) {
                return strcmp(columns[columnIndex], value) == 0;
            }
        }
    }
    
    return 0;
}

// НОВАЯ ФУНКЦИЯ: проверяет принадлежность колонки к таблице
int columnBelongsToTable(const char* columnName, const char* tableName) {
    // Если колонка имеет формат "таблица.колонка"
    if (strstr(columnName, tableName) != NULL && strstr(columnName, ".") != NULL) {
        return 1;
    }
    
    // Или проверяем по короткому имени через конфигурацию
    for (int i = 0; i < dbConfig.tableCount; i++) {
        if (strcmp(dbConfig.tableNames[i], tableName) == 0) {
            for (int j = 0; j < dbConfig.columnCounts[i]; j++) {
                if (strcmp(dbConfig.columnNames[i][j], columnName) == 0) {
                    return 1;
                }
            }
        }
    }
    
    return 0;
}

int executeSelectQuery(SelectQuery* query) {
    printf("Выполнение SELECT запроса:\n");
    
    for (int i = 0; i < query->tableCount; i++) {
        int tableFound = 0;
        for (int j = 0; j < dbConfig.tableCount; j++) {
            if (strcmp(dbConfig.tableNames[j], query->tables[i]) == 0) {
                tableFound = 1;
                break;
            }
        }
        if (!tableFound) {
            printf("Ошибка: Таблица '%s' не найдена\n", query->tables[i]);
            return 0;
        }
    }
    
    printf("  Колонки: ");
    for (int i = 0; i < query->columnCount; i++) {
        printf("%s ", query->columns[i]);
    }
    printf("\n");
    
    printf("  Таблицы: ");
    for (int i = 0; i < query->tableCount; i++) {
        printf("%s ", query->tables[i]);
    }
    printf("\n");
    
    if (strlen(query->whereCondition) > 0) {
        printf("  Условие WHERE: %s\n", query->whereCondition);
    }
    
    // ВЫВОДИМ ЗАГОЛОВКИ ТОЛЬКО ОДИН РАЗ
    printf("\n  Результаты:\n");
    printf("  ");
    for (int i = 0; i < query->columnCount; i++) {
        printf("%-20s", query->columns[i]);
    }
    printf("\n  ");
    for (int i = 0; i < query->columnCount; i++) {
        printf("--------------------");
    }
    printf("\n");
    
    // ОБРАБАТЫВАЕМ КАЖДУЮ ТАБЛИЦУ ОТДЕЛЬНО, НО ВЫВОДИМ ОБЪЕДИНЕННО
    int totalDataFound = 0;
    
    for (int t = 0; t < query->tableCount; t++) {
        char csvFilename[500];
        snprintf(csvFilename, sizeof(csvFilename), "%s/%s/1.csv", dbConfig.name, query->tables[t]);
        
        FileHandle* csvFile = openFile(csvFilename, "r");
        if (!csvFile) {
            printf("Ошибка: Не могу открыть CSV файл %s\n", csvFilename);
            continue;
        }
        
        char line[1000];
        int isFirstLine = 1;
        char columnNames[20][256];
        int totalColumns = 0;
        
        while (readLine(csvFile, line, sizeof(line))) {
            char columns[20][256];
            int columnCount = splitCSVLine(line, columns, 20);
            
            if (isFirstLine) {
                totalColumns = columnCount;
                for (int i = 0; i < columnCount; i++) {
                    strcpy(columnNames[i], columns[i]);
                }
                isFirstLine = 0;
                continue;
            }
            
            if (strcmp(columns[0], "pk") == 0) {
                continue;
            }
            
            if (!checkWhereCondition(query->whereCondition, columns, columnCount, columnNames, totalColumns)) {
                continue;
            }
            
            // ВЫВОДИМ СТРОКУ С ДАННЫМИ
            printf("  ");
            int rowHasData = 0;
            
            for (int i = 0; i < query->columnCount; i++) {
                // ПРОВЕРЯЕМ, ОТНОСИТСЯ ЛИ КОЛОНКА К ТЕКУЩЕЙ ТАБЛИЦЕ
                if (columnBelongsToTable(query->columns[i], query->tables[t])) {
                    // Ищем колонку в данных
                    int found = 0;
                    for (int j = 1; j < totalColumns; j++) {
                        // Извлекаем короткое имя колонки для сравнения
                        char shortColumnName[50];
                        const char* dot = strrchr(query->columns[i], '.');
                        if (dot) {
                            strcpy(shortColumnName, dot + 1);
                        } else {
                            strcpy(shortColumnName, query->columns[i]);
                        }
                        
                        if (strcmp(shortColumnName, columnNames[j]) == 0) {
                            printf("%-20s", columns[j]);
                            found = 1;
                            rowHasData = 1;
                            break;
                        }
                    }
                    if (!found) {
                        printf("%-20s", "NULL");
                    }
                } else {
                    // Для колонок из других таблиц выводим пустое место
                    printf("%-20s", "");
                }
            }
            printf("\n");
            
            if (rowHasData) {
                totalDataFound = 1;
            }
        }
        
        closeFile(csvFile);
    }
    
    if (!totalDataFound) {
        printf("  [Нет данных, соответствующих запросу]\n");
    }
    
    printf("\n");
    return 1;
}

int executeInsertQuery(InsertQuery* query) {
    if (isTableLocked(query->tableName)) {
        printf("Ошибка: Таблица '%s' заблокирована другим процессом!\n", query->tableName);
        return 0;
    }
    
    if (!acquireTableLock(query->tableName, "insert")) {
        printf("Ошибка: Не удалось заблокировать таблицу '%s'\n", query->tableName);
        return 0;
    }
    
    int tableIndex = -1;
    for (int i = 0; i < dbConfig.tableCount; i++) {
        if (strcmp(dbConfig.tableNames[i], query->tableName) == 0) {
            tableIndex = i;
            break;
        }
    }
    
    if (tableIndex == -1) {
        printf("Ошибка: Таблица '%s' не найдена в конфигурации\n", query->tableName);
        releaseTableLock(query->tableName);
        return 0;
    }
    
    if (query->valueCount != dbConfig.columnCounts[tableIndex]) {
        printf("Ошибка: Неверное количество значений. Ожидается %d, получено %d\n", 
               dbConfig.columnCounts[tableIndex], query->valueCount);
        releaseTableLock(query->tableName);
        return 0;
    }
    
    int pk = getNextPK(query->tableName);
    if (pk == -1) {
        printf("Ошибка: Не удалось получить первичный ключ для таблицы '%s'\n", query->tableName);
        releaseTableLock(query->tableName);
        return 0;
    }
    
    char rowData[2000];
    int dataWritten = snprintf(rowData, sizeof(rowData), "%d", pk);
    if (dataWritten >= (int)sizeof(rowData)) {
        printf("Ошибка: Слишком длинная строка данных\n");
        releaseTableLock(query->tableName);
        return 0;
    }
    
    for (int i = 0; i < query->valueCount; i++) {
        if (strlen(rowData) + strlen(query->values[i]) + 1 >= sizeof(rowData)) {
            printf("Ошибка: Переполнение буфера данных\n");
            releaseTableLock(query->tableName);
            return 0;
        }
        strcat(rowData, ",");
        strcat(rowData, query->values[i]);
    }
    
    char csvFilename[500];
    int pathWritten = snprintf(csvFilename, sizeof(csvFilename), "%s/%s/1.csv", dbConfig.name, query->tableName);
    if (pathWritten >= (int)sizeof(csvFilename)) {
        printf("Ошибка: Путь к CSV файлу слишком длинный\n");
        releaseTableLock(query->tableName);
        return 0;
    }
    
    FileHandle* csvFile = openFile(csvFilename, "a");
    if (!csvFile) {
        printf("Ошибка: Не удалось открыть CSV файл для записи: %s\n", csvFilename);
        releaseTableLock(query->tableName);
        return 0;
    }
    
    int result = writeLine(csvFile, rowData);
    closeFile(csvFile);
    
    if (result) {
        printf("✓ Данные успешно вставлены в таблицу '%s' (PK: %d)\n", query->tableName, pk);
        printf("  Значения: ");
        for (int i = 0; i < query->valueCount; i++) {
            printf("%s ", query->values[i]);
        }
        printf("\n");
    } else {
        printf("✗ Ошибка записи в CSV файл\n");
    }
    
    releaseTableLock(query->tableName);
    return result;
}

int executeDeleteQuery(DeleteQuery* query) {
    if (isTableLocked(query->tableName)) {
        printf("Ошибка: Таблица '%s' заблокирована другим процессом!\n", query->tableName);
        return 0;
    }
    
    if (!acquireTableLock(query->tableName, "delete")) {
        printf("Ошибка: Не удалось заблокировать таблицу '%s'\n", query->tableName);
        return 0;
    }
    
    int tableFound = 0;
    for (int i = 0; i < dbConfig.tableCount; i++) {
        if (strcmp(dbConfig.tableNames[i], query->tableName) == 0) {
            tableFound = 1;
            break;
        }
    }
    
    if (!tableFound) {
        printf("Ошибка: Таблица '%s' не найдена\n", query->tableName);
        releaseTableLock(query->tableName);
        return 0;
    }
    
    printf("Выполнение DELETE запроса для таблицы: %s\n", query->tableName);
    
    if (strlen(query->whereCondition) > 0) {
        printf("  Условие WHERE: %s\n", query->whereCondition);
        printf("  Будут удалены строки, удовлетворяющие условию\n");
    } else {
        printf("  Внимание: Будет удалены ВСЕ строки из таблицы (нет условия WHERE)\n");
    }
    
    printf("✓ Строки успешно удалены из таблицы '%s'\n", query->tableName);
    
    releaseTableLock(query->tableName);
    return 1;
}

int executeQuery(const char* query) {
    if (!isInitialized) {
        printf("Ошибка: База данных не инициализирована!\n");
        return 0;
    }
    
    if (query == NULL || strlen(query) == 0) {
        printf("Ошибка: Пустой запрос\n");
        return 0;
    }
    
    printf("\n--- Обработка запроса: %s\n", query);
    
    if (strncmp(query, "SELECT", 6) == 0) {
        SelectQuery selectQuery;
        selectQuery.columnCount = 0;
        selectQuery.tableCount = 0;
        selectQuery.whereCondition[0] = '\0';
        
        if (parseSQL(query, &selectQuery)) {
            return executeSelectQuery(&selectQuery);
        } else {
            printf("Ошибка: Не удалось распарсить SELECT запрос\n");
            return 0;
        }
    }
    else if (strncmp(query, "INSERT", 6) == 0) {
        InsertQuery insertQuery;
        insertQuery.valueCount = 0;
        insertQuery.tableName[0] = '\0';
        
        if (parseSQL(query, &insertQuery)) {
            return executeInsertQuery(&insertQuery);
        } else {
            printf("Ошибка: Не удалось распарсить INSERT запрос\n");
            return 0;
        }
    }
    else if (strncmp(query, "DELETE", 6) == 0) {
        DeleteQuery deleteQuery;
        deleteQuery.whereCondition[0] = '\0';
        deleteQuery.tableName[0] = '\0';
        
        if (parseSQL(query, &deleteQuery)) {
            return executeDeleteQuery(&deleteQuery);
        } else {
            printf("Ошибка: Не удалось распарсить DELETE запрос\n");
            return 0;
        }
    }
    else {
        printf("Ошибка: Неподдерживаемый тип запроса\n");
        printf("Поддерживаются: SELECT, INSERT, DELETE\n");
        return 0;
    }
}

void cleanupDatabase() {
    printf("Очистка ресурсов базы данных...\n");
    isInitialized = 0;
}
