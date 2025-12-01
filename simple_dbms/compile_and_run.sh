#!/bin/bash
echo "Компиляция Простой СУБД..."
mkdir -p build
mkdir -p data  # Создаем папку data если её нет

# Компилируем с флагами для отладки
g++ -o build/dbms src/*.cpp -Wall -Wextra

if [ $? -eq 0 ]; then
    echo "Компиляция успешна! Запуск СУБД..."
    ./build/dbms
else
    echo "Ошибка компиляции!"
fi
