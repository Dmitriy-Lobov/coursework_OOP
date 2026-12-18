#ifndef PHONE_H
#define PHONE_H

#include <string>

// Тип телефона
enum class PhoneType {
    Work,    // Рабочий
    Home,    // Домашний
    Office   // Служебный
};

// Преобразуем тип в строку (для файла)
inline std::string phoneTypeToString(PhoneType t) {
    switch (t) {
        case PhoneType::Work:   return "Work";
        case PhoneType::Home:   return "Home";
        case PhoneType::Office: return "Office";
    }
    return "Work";
}

// Преобразуем строку в тип
inline PhoneType stringToPhoneType(const std::string& s) {
    if (s == "Home")   return PhoneType::Home;
    if (s == "Office") return PhoneType::Office;
    return PhoneType::Work;
}

class Phone {
public:
    PhoneType type;
    std::string number;

    Phone() : type(PhoneType::Work) {}
    Phone(PhoneType t, const std::string& num) : type(t), number(num) {}
};

#endif // PHONE_H
