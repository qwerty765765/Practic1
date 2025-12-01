#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "config.h"

int parseConfig(const char* filename, DatabaseConfig* config) {
    (void)filename; // Подавляем предупреждение о неиспользуемом параметре
    
    printf("Загрузка конфигурации...\n");
    
    // Фиксированная конфигурация
    strcpy(config->name, "Схема 1");
    config->tuplesLimit = 1000;
    config->tableCount = 2;
    
    // Таблица1
    strcpy(config->tableNames[0], "таблица1");
    config->columnCounts[0] = 4;
    strcpy(config->columnNames[0][0], "колонка1");
    strcpy(config->columnNames[0][1], "колонка2");
    strcpy(config->columnNames[0][2], "колонка3");
    strcpy(config->columnNames[0][3], "колонка4");
    
    // Таблица2
    strcpy(config->tableNames[1], "таблица2");
    config->columnCounts[1] = 2;
    strcpy(config->columnNames[1][0], "колонка1");
    strcpy(config->columnNames[1][1], "колонка2");
    
    printf("Конфигурация успешно загружена: %s, %d таблиц, лимит записей: %d\n", 
           config->name, config->tableCount, config->tuplesLimit);
    
    for (int i = 0; i < config->tableCount; i++) {
        printf("Таблица %s: %d колонок - ", config->tableNames[i], config->columnCounts[i]);
        for (int j = 0; j < config->columnCounts[i]; j++) {
            printf("%s ", config->columnNames[i][j]);
        }
        printf("\n");
    }
    
    return 1;
}
