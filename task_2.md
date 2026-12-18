# README для Задачи 2


# Телефонный справочник — Задача 2

Графическая версия на Qt 5 с переключением между файлом и PostgreSQL.

## Сборка через Qt Creator (CMake)

1. Открыть `CMakeLists.txt` в Qt Creator
2. Выбрать Kit: **Desktop Qt 5.14.2 MinGW 64-bit**
3. `Build → Run CMake` → `Build → Rebuild All` → `Run`
4. В Qt Creator выбрать цель **PhoneBookGui** (не PhoneBookConsole)

## Переключение хранилища

Скопируйте `config.ini` в папку сборки и отредактируйье его
