#ifndef VALIDATOR_H
#define VALIDATOR_H

#include <string>
#include "Contact.h"

class Validator {
public:
    // Удалить пробелы по краям
    static std::string trim(const std::string& s);

    // Проверка ФИО
    static bool isValidName(const std::string& name);

    // Проверка телефона (все 6 форматов из задания)
    static bool isValidPhone(const std::string& phone);

    // Проверка email
    static bool isValidEmail(const std::string& email);

    // Проверка даты рождения
    static bool isValidBirthDate(const std::string& date);

    // Полная проверка контакта (возвращает пустую строку если всё ок,
    // иначе — текст ошибки)
    static std::string validate(const Contact& c);
};

#endif // VALIDATOR_H
