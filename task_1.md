# Телефонный справочник — Задача 1

Консольная версия на чистом C++ (без Qt).

## Сборка через Qt Creator (CMake)

1. Открыть `CMakeLists.txt` в Qt Creator
2. Выбрать Kit: **Desktop Qt 5.14.2 MinGW 64-bit**
3. `Build → Run CMake` → `Build → Rebuild All` → `Run`

## Альтернативная сборка через командную строку (без Qt Creator)

Если установлен MinGW (g++), можно собрать вручную:

```bash
cd D:\Qt projects\Phonebook

g++ -std=c++17 -finput-charset=UTF-8 -fexec-charset=CP1251 ^
    main_console.cpp Validator.cpp FileContactRepository.cpp ContactService.cpp ^
    -o PhoneBookConsole.exe

PhoneBookConsole.exe

Для корректного отображения кириллицы в обычной консоли Windows перед запуском выполните:
chcp 65001
