#ifndef PHONE_H
#define PHONE_H

#include <string>
#include <QMetaType>  // ← ВАЖНО: должен быть ДО Q_DECLARE_METATYPE

// Перечисление типов телефонов
enum class PhoneType {
    Work,    // Рабочий
    Home,    // Домашний
    Office   // Служебный
};

// Регистрируем enum в мета-системе Qt, чтобы его можно было хранить в QVariant
Q_DECLARE_METATYPE(PhoneType)

// Преобразует PhoneType в строку
inline std::string phoneTypeToString(PhoneType t) {
    switch (t) {
        case PhoneType::Work:   return "Work";
        case PhoneType::Home:   return "Home";
        case PhoneType::Office: return "Office";
    }
    return "Work";
}

// Преобразует строку в PhoneType
inline PhoneType stringToPhoneType(const std::string& s) {
    if (s == "Home")   return PhoneType::Home;
    if (s == "Office") return PhoneType::Office;
    return PhoneType::Work;
}

// Класс, хранящий один номер телефона и его тип
class Phone {
public:
    PhoneType type;
    std::string number;

    Phone() : type(PhoneType::Work) {}
    Phone(PhoneType t, const std::string& num) : type(t), number(num) {}
};

#endif // PHONE_H
