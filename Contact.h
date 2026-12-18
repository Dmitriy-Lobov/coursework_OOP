#ifndef CONTACT_H
#define CONTACT_H

#include <string>
#include <vector>
#include "Phone.h"

class Contact {
public:
    int id;
    std::string lastName;    // Фамилия (обязательно)
    std::string firstName;   // Имя (обязательно)
    std::string middleName;  // Отчество
    std::string address;
    std::string birthDate;   // Формат: дд.мм.гггг
    std::string email;       // Обязательно
    std::vector<Phone> phones; // Минимум 1

    Contact() : id(0) {}
};

#endif // CONTACT_H
