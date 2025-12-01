#include <stdio.h>
#include <string.h>
#include "database.h"

void showMenu() {
    printf("\n=== Простая СУБД ===\n");
    printf("1. Выполнить стандартные запросы\n");
    printf("2. Ввести свой запрос\n");
    printf("3. Выход\n");
    printf("Выберите опцию: ");
}

int main() {
    printf("Запуск Простой СУБД...\n");
    
    if (!initializeDatabase("data/schema.json")) {
        printf("Ошибка инициализации базы данных!\n");
        return 1;
    }
    
    printf("База данных успешно инициализирована!\n");
    
    int choice;
    char customQuery[1000];
    
    do {
        showMenu();
        scanf("%d", &choice);
        getchar();
        
        switch(choice) {
            case 1: {
                const char* queries[] = {
                    "INSERT INTO таблица1 VALUES ('somedata', '12345', 'test3', 'test4')",
                    "INSERT INTO таблица2 VALUES ('data1', 'data2')",
                    "SELECT таблица1.колонка1, таблица2.колонка1 FROM таблица1, таблица2",
                    "SELECT таблица1.колонка1, таблица2.колонка1 FROM таблица1, таблица2 WHERE таблица1.колонка1 = таблица2.колонка2",
                    "DELETE FROM таблица1 WHERE таблица1.колонка1 = '123'"
                };
                
                for (int i = 0; i < 5; i++) {
                    printf("\nВыполнение запроса %d: %s\n", i+1, queries[i]);
                    if (executeQuery(queries[i])) {
                        printf("✓ Запрос выполнен успешно!\n");
                    } else {
                        printf("✗ Ошибка выполнения запроса!\n");
                    }
                }
                break;
            }
            
            case 2: {
                printf("Введите SQL запрос: ");
                fgets(customQuery, sizeof(customQuery), stdin);
                customQuery[strcspn(customQuery, "\n")] = '\0';
                
                if (strlen(customQuery) > 0) {
                    printf("Выполняется: %s\n", customQuery);
                    if (executeQuery(customQuery)) {
                        printf("✓ Запрос выполнен успешно!\n");
                    } else {
                        printf("✗ Ошибка выполнения запроса!\n");
                    }
                }
                break;
            }
            
            case 3:
                printf("Завершение работы...\n");
                break;
                
            default:
                printf("Неверная опция!\n");
        }
    } while (choice != 3);
    
    cleanupDatabase();
    printf("База данных остановлена.\n");
    
    return 0;
}
