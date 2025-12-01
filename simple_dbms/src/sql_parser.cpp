#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "sql_parser.h"

void skipWhitespace(const char** query) {
    while (**query && isspace((unsigned char)**query)) {
        (*query)++;
    }
}

int parseIdentifier(const char** query, char* output) {
    skipWhitespace(query);
    
    int i = 0;
    while (**query && 
           (isalnum((unsigned char)**query) || 
            **query == '_' || 
            **query == '.' || 
            (unsigned char)**query > 127)) {
        output[i++] = **query;
        (*query)++;
        
        if (i >= 255) break;
    }
    output[i] = '\0';
    
    return i > 0;
}

int parseString(const char** query, char* output) {
    skipWhitespace(query);
    
    if (**query != '\'') return 0;
    (*query)++;
    
    int i = 0;
    while (**query && **query != '\'') {
        output[i++] = **query;
        (*query)++;
        
        if (i >= 255) break;
    }
    
    if (**query == '\'') {
        (*query)++;
        output[i] = '\0';
        return 1;
    }
    
    return 0;
}

// Функция для извлечения имени колонки из полного имени (таблица.колонка)
void extractColumnName(const char* fullName, char* columnName) {
    const char* dot = strrchr(fullName, '.');
    if (dot) {
        strcpy(columnName, dot + 1);
    } else {
        strcpy(columnName, fullName);
    }
}

int parseSQL(const char* query, void* queryStruct) {
    const char* ptr = query;
    skipWhitespace(&ptr);
    
    printf("Отладка парсера: начали разбор запроса: %s\n", query);
    
    if (strncmp(ptr, "SELECT", 6) == 0) {
        ptr += 6;
        SelectQuery* select = (SelectQuery*)queryStruct;
        select->columnCount = 0;
        select->tableCount = 0;
        select->whereCondition[0] = '\0';
        
        printf("Отладка: найден SELECT\n");
        
        skipWhitespace(&ptr);
        
        // Парсим колонки
        while (*ptr && strncmp(ptr, "FROM", 4) != 0) {
            char fullColumnName[100];
            if (parseIdentifier(&ptr, fullColumnName)) {
                // Сохраняем полное имя колонки
                strcpy(select->columns[select->columnCount], fullColumnName);
                
                // Извлекаем короткое имя для внутреннего использования
                char columnName[50];
                extractColumnName(fullColumnName, columnName);
                strcpy(select->columnNames[select->columnCount], columnName);
                
                select->columnCount++;
                printf("Отладка: найдена колонка '%s' (полное имя: '%s')\n", columnName, fullColumnName);
            }
            skipWhitespace(&ptr);
            if (*ptr == ',') {
                ptr++;
                skipWhitespace(&ptr);
            }
        }
        
        if (strncmp(ptr, "FROM", 4) == 0) {
            ptr += 4;
            skipWhitespace(&ptr);
            printf("Отладка: найден FROM\n");
            
            // Парсим таблицы
            while (*ptr && *ptr != ';' && strncmp(ptr, "WHERE", 5) != 0) {
                char table[50];
                if (parseIdentifier(&ptr, table)) {
                    strcpy(select->tables[select->tableCount], table);
                    select->tableCount++;
                    printf("Отладка: найдена таблица '%s'\n", table);
                }
                skipWhitespace(&ptr);
                if (*ptr == ',') {
                    ptr++;
                    skipWhitespace(&ptr);
                }
            }
            
            if (strncmp(ptr, "WHERE", 5) == 0) {
                ptr += 5;
                skipWhitespace(&ptr);
                printf("Отладка: найден WHERE\n");
                
                int i = 0;
                while (*ptr && *ptr != ';') {
                    select->whereCondition[i++] = *ptr++;
                    if (i >= 499) break;
                }
                select->whereCondition[i] = '\0';
                printf("Отладка: условие WHERE '%s'\n", select->whereCondition);
            }
        }
        
        printf("Отладка: SELECT разобран - %d колонок, %d таблиц\n", 
               select->columnCount, select->tableCount);
        return 1;
    }
    else if (strncmp(ptr, "INSERT", 6) == 0) {
        ptr += 6;
        InsertQuery* insert = (InsertQuery*)queryStruct;
        insert->valueCount = 0;
        insert->tableName[0] = '\0';
        
        printf("Отладка: найден INSERT\n");
        
        skipWhitespace(&ptr);
        
        if (strncmp(ptr, "INTO", 4) == 0) {
            ptr += 4;
            skipWhitespace(&ptr);
            printf("Отладка: найден INTO\n");
            
            if (parseIdentifier(&ptr, insert->tableName)) {
                printf("Отладка: найдена таблица '%s'\n", insert->tableName);
            } else {
                printf("Отладка: не удалось найти название таблицы после INTO\n");
                return 0;
            }
            
            skipWhitespace(&ptr);
            
            if (strncmp(ptr, "VALUES", 6) == 0) {
                ptr += 6;
                skipWhitespace(&ptr);
                printf("Отладка: найден VALUES\n");
                
                if (*ptr == '(') {
                    ptr++;
                    skipWhitespace(&ptr);
                    
                    while (*ptr && *ptr != ')' && *ptr != ';') {
                        char value[256];
                        if (parseString(&ptr, value)) {
                            strcpy(insert->values[insert->valueCount], value);
                            insert->valueCount++;
                            printf("Отладка: найдено значение '%s'\n", value);
                        } else {
                            printf("Отладка: не удалось распарсить значение\n");
                            break;
                        }
                        skipWhitespace(&ptr);
                        if (*ptr == ',') {
                            ptr++;
                            skipWhitespace(&ptr);
                        }
                    }
                    
                    if (*ptr == ')') {
                        ptr++;
                        printf("Отладка: INSERT разобран успешно - таблица '%s', %d значений\n", 
                               insert->tableName, insert->valueCount);
                        return 1;
                    } else {
                        printf("Отладка: ожидалась закрывающая скобка ')'\n");
                    }
                } else {
                    printf("Отладка: ожидалась открывающая скобка '(' после VALUES\n");
                }
            } else {
                printf("Отладка: ожидалось ключевое слово VALUES\n");
            }
        } else {
            printf("Отладка: ожидалось ключевое слово INTO\n");
        }
        
        printf("Отладка: ошибка разбора INSERT\n");
        return 0;
    }
    else if (strncmp(ptr, "DELETE", 6) == 0) {
        ptr += 6;
        DeleteQuery* deleteQuery = (DeleteQuery*)queryStruct;
        deleteQuery->whereCondition[0] = '\0';
        deleteQuery->tableName[0] = '\0';
        
        printf("Отладка: найден DELETE\n");
        
        skipWhitespace(&ptr);
        
        if (strncmp(ptr, "FROM", 4) == 0) {
            ptr += 4;
            skipWhitespace(&ptr);
            printf("Отладка: найден FROM\n");
            
            if (parseIdentifier(&ptr, deleteQuery->tableName)) {
                printf("Отладка: найдена таблица '%s'\n", deleteQuery->tableName);
            } else {
                printf("Отладка: не удалось найти название таблицы\n");
                return 0;
            }
            
            skipWhitespace(&ptr);
            
            if (strncmp(ptr, "WHERE", 5) == 0) {
                ptr += 5;
                skipWhitespace(&ptr);
                printf("Отладка: найден WHERE\n");
                
                int i = 0;
                while (*ptr && *ptr != ';') {
                    deleteQuery->whereCondition[i++] = *ptr++;
                    if (i >= 499) break;
                }
                deleteQuery->whereCondition[i] = '\0';
                printf("Отладка: условие WHERE '%s'\n", deleteQuery->whereCondition);
            }
            
            printf("Отладка: DELETE разобран - таблица '%s'\n", deleteQuery->tableName);
            return 1;
        }
        
        printf("Отладка: ошибка разбора DELETE\n");
        return 0;
    }
    
    printf("Отладка: неизвестный тип запроса\n");
    return 0;
}
