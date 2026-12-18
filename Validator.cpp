#include "Validator.h"
#include <algorithm>
#include <ctime>
#include <cctype>

// Удаляем пробелы и служебные символы по краям строки
std::string Validator::trim(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    size_t end   = s.find_last_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    return s.substr(start, end - start + 1);
}

// Вспомогательная функция: проверяет, является ли байт началом
// кириллического символа в UTF-8 (0xD0 или 0xD1)
static bool isCyrillicStart(unsigned char c) {
    return c == 0xD0 || c == 0xD1;
}

// Проверка ФИО.
bool Validator::isValidName(const std::string& raw) {
    std::string s = trim(raw);
    if (s.empty()) return false;
    if (s[0] == '-' || s.back() == '-') return false;

    size_t i = 0;
    bool hasLetter = false;
    while (i < s.size()) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) {
            if (std::isalpha(c)) { hasLetter = true; ++i; }
            else if (std::isdigit(c)) { ++i; }
            else if (c == ' ' || c == '-') { ++i; }
            else return false;
        }
        else if (isCyrillicStart(c)) {
            if (i + 1 >= s.size()) return false;
            unsigned char next = static_cast<unsigned char>(s[i + 1]);
            if (next < 0x80 || next > 0xBF) return false;
            hasLetter = true;
            i += 2;
        }
        else return false;
    }
    return hasLetter;
}

// Проверка телефона.
bool Validator::isValidPhone(const std::string& raw) {
    std::string s = trim(raw);
    s.erase(std::remove(s.begin(), s.end(), ' '), s.end());

    if (s.empty()) return false;

    size_t pos = 0;

    // 1. Префикс: +7 или 8
    if (s[pos] == '+') {
        if (pos + 1 >= s.size() || s[pos + 1] != '7') return false;
        pos += 2;
    } else if (s[pos] == '8') {
        pos += 1;
    } else {
        return false;
    }

    // 2. Код региона: (XXX) или XXX
    if (pos >= s.size()) return false;

    if (s[pos] == '(') {
        // Формат (XXX)
        if (pos + 4 >= s.size()) return false;
        if (s[pos + 4] != ')') return false;
        for (int i = 1; i <= 3; ++i) {
            if (!std::isdigit(static_cast<unsigned char>(s[pos + i]))) return false;
        }
        pos += 5;  // пропускаем (XXX)
    } else {
        // Формат XXX (3 цифры)
        if (pos + 2 >= s.size()) return false;
        for (int i = 0; i < 3; ++i) {
            if (!std::isdigit(static_cast<unsigned char>(s[pos + i]))) return false;
        }
        pos += 3;
    }

    // 3. Оставшиеся 7 цифр, возможно с дефисами в формате XXX-XX-XX
    // Собираем только цифры
    std::string digits;
    for (size_t i = pos; i < s.size(); ++i) {
        if (std::isdigit(static_cast<unsigned char>(s[i]))) {
            digits += s[i];
        } else if (s[i] == '-') {
            continue;  // дефисы разрешены
        } else {
            return false;  // недопустимый символ
        }
    }

    if (digits.size() != 7) return false;

    // Проверяем формат дефисов: либо все слитно, либо XXX-XX-XX
    std::string rest = s.substr(pos);
    if (rest.find('-') == std::string::npos) {
        // Все слитно: XXXXXXX
        return true;
    } else {
        // Должно быть XXX-XX-XX
        // Проверяем позиции дефисов
        if (rest.size() != 9) return false;  // 7 цифр + 2 дефиса
        if (rest[3] != '-' || rest[6] != '-') return false;
        return true;
    }
}

// Проверка email.
bool Validator::isValidEmail(const std::string& raw) {
    std::string s = trim(raw);
    if (s.empty()) return false;

    // Ищем @
    size_t atPos = s.find('@');
    if (atPos == std::string::npos || atPos == 0 || atPos == s.size() - 1) return false;

    // Проверяем локальную часть (до @): только латиница и цифры
    for (size_t i = 0; i < atPos; ++i) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (!std::isalnum(c)) return false;
    }

    // Проверяем домен (после @): латиница, цифры, точки
    for (size_t i = atPos + 1; i < s.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (!std::isalnum(c) && c != '.') return false;
    }

    // Домен не должен начинаться или заканчиваться точкой
    if (s[atPos + 1] == '.' || s.back() == '.') return false;

    return true;
}

// Проверка даты рождения
bool Validator::isValidBirthDate(const std::string& raw) {
    std::string s = trim(raw);
    if (s.size() != 10) return false;
    if (s[2] != '.' || s[5] != '.') return false;

    // Проверяем, что все остальные символы — цифры
    for (size_t i = 0; i < s.size(); ++i) {
        if (i == 2 || i == 5) continue;
        if (!std::isdigit(static_cast<unsigned char>(s[i]))) return false;
    }

    int d = std::stoi(s.substr(0, 2));
    int m = std::stoi(s.substr(3, 2));
    int y = std::stoi(s.substr(6, 4));

    if (m < 1 || m > 12) return false;
    if (y < 1900 || y > 2100) return false;

    int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if ((y % 4 == 0 && y % 100 != 0) || (y % 400 == 0))
        daysInMonth[1] = 29;

    if (d < 1 || d > daysInMonth[m - 1]) return false;

    // Дата должна быть меньше текущей
    time_t now = time(nullptr);
    struct tm* t = localtime(&now);
    int todayY = t->tm_year + 1900;
    int todayM = t->tm_mon + 1;
    int todayD = t->tm_mday;

    if (y > todayY) return false;
    if (y == todayY && m > todayM) return false;
    if (y == todayY && m == todayM && d >= todayD) return false;

    return true;
}

// Полная проверка контакта.
std::string Validator::validate(const Contact& c) {
    if (!isValidName(c.lastName))  return "Неверная фамилия";
    if (!isValidName(c.firstName)) return "Неверное имя";
    if (!c.middleName.empty() && !isValidName(c.middleName))
        return "Неверное отчество";
    if (!isValidEmail(c.email))    return "Неверный email";
    if (c.phones.empty())          return "Нужен хотя бы один телефон";
    for (const auto& p : c.phones) {
        if (!isValidPhone(p.number))
            return "Неверный телефон: " + p.number;
    }
    if (!c.birthDate.empty() && !isValidBirthDate(c.birthDate))
        return "Неверная дата рождения";
    return "";
}
