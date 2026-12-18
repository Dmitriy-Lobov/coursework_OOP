#include "ContactService.h"
#include "FileContactRepository.h"
#include "Validator.h"
#include <iostream>
#include <limits>
#include <clocale>
#include <exception>

using namespace std;

// Вывод одного контакта в консоль
void printContact(const Contact& c) {
    cout << "ID: " << c.id
         << " | " << c.lastName << " " << c.firstName << " " << c.middleName
         << " | Email: " << c.email
         << " | Тел: ";
    for (size_t i = 0; i < c.phones.size(); ++i) {
        if (i > 0) cout << ", ";
        cout << phoneTypeToString(c.phones[i].type) << ":" << c.phones[i].number;
    }
    if (!c.birthDate.empty()) cout << " | ДР: " << c.birthDate;
    if (!c.address.empty()) cout << " | Адрес: " << c.address;
    cout << endl;
}

// ввод типа телефона
PhoneType choosePhoneType() {
    int t = 1;
    while (true) {
        cout << "Тип телефона (1-Work, 2-Home, 3-Office): ";
        if (cin >> t && t >= 1 && t <= 3) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            if (t == 2) return PhoneType::Home;
            if (t == 3) return PhoneType::Office;
            return PhoneType::Work;
        }
        // Если ввод сломался — очищаем состояние и буфер
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Нужно число 1, 2 или 3.\n";
    }
}

//чтение строки
bool safeGetline(const string& prompt, string& result) {
    cout << prompt;
    if (!getline(cin, result)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        if (!getline(cin, result)) return false;
    }
    return true;
}

// чтение целого числа в заданном диапазоне
bool safeReadInt(const string& prompt, int& value, int minVal, int maxVal) {
    cout << prompt;
    while (true) {
        if (cin >> value && value >= minVal && value <= maxVal) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return true;
        }
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Неверный ввод. Введите число от " << minVal << " до " << maxVal << ": ";
    }
}

int main() {
    try {
        setlocale(LC_ALL, "Russian");

        FileContactRepository repo("contacts.csv");
        ContactService service(&repo);

        int choice = 0;

        do {
            cout << "\n=== Телефонный справочник ===\n"
                 << "1. Показать все\n"
                 << "2. Добавить\n"
                 << "3. Удалить\n"
                 << "4. Редактировать\n"
                 << "5. Поиск\n"
                 << "0. Выход\n"
                 << "Выбор: ";

            //чтение выбора меню
            if (!(cin >> choice)) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "Неверный ввод. Попробуйте снова.\n";
                continue;
            }
            cin.ignore(numeric_limits<streamsize>::max(), '\n');

            // ===== 1. Показать все =====
            if (choice == 1) {
                auto all = service.getAll();
                if (all.empty()) {
                    cout << "Справочник пуст.\n";
                } else {
                    for (const auto& c : all) printContact(c);
                }
            }
            // ===== 2. Добавить =====
            else if (choice == 2) {
                Contact c;

                safeGetline("Фамилия: ", c.lastName);
                safeGetline("Имя: ", c.firstName);
                safeGetline("Отчество: ", c.middleName);
                safeGetline("Адрес: ", c.address);
                safeGetline("Дата рождения (дд.мм.гггг, можно пропустить): ", c.birthDate);
                safeGetline("Email: ", c.email);

                // Количество телефонов
                int n = 0;
                safeReadInt("Сколько телефонов добавить (1-10): ", n, 1, 10);

                for (int i = 0; i < n; ++i) {
                    cout << "--- Телефон #" << (i + 1) << " ---\n";
                    PhoneType t = choosePhoneType();
                    string num;
                    safeGetline("Номер: ", num);
                    c.phones.emplace_back(t, num);
                }

                // Пытаемся добавить через сервис
                string err = service.add(c);
                if (err.empty()) {
                    cout << "Контакт добавлен.\n";
                } else {
                    cout << "Ошибка: " << err << "\n";
                }
            }
            // ===== 3. Удалить =====
            else if (choice == 3) {
                int id = 0;
                safeReadInt("ID для удаления: ", id, 0, 1000000);
                service.remove(id);
                cout << "Контакт удалён (если существовал).\n";
            }
            // ===== 4. Редактировать =====
            else if (choice == 4) {
                int id = 0;
                safeReadInt("ID для редактирования: ", id, 0, 1000000);

                auto all = service.getAll();
                Contact* target = nullptr;
                for (auto& c : all) {
                    if (c.id == id) {
                        target = &c;
                        break;
                    }
                }

                if (!target) {
                    cout << "Контакт с таким ID не найден.\n";
                    continue;
                }

                cout << "Редактирование контакта #" << id << "\n";
                cout << "(оставьте поле пустым, чтобы не менять)\n";

                string tmp;
                safeGetline("Новая фамилия [" + target->lastName + "]: ", tmp);
                if (!tmp.empty()) target->lastName = tmp;

                safeGetline("Новое имя [" + target->firstName + "]: ", tmp);
                if (!tmp.empty()) target->firstName = tmp;

                safeGetline("Новое отчество [" + target->middleName + "]: ", tmp);
                if (!tmp.empty()) target->middleName = tmp;

                safeGetline("Новый адрес [" + target->address + "]: ", tmp);
                if (!tmp.empty()) target->address = tmp;

                safeGetline("Новая дата рождения [" + target->birthDate + "]: ", tmp);
                if (!tmp.empty()) target->birthDate = tmp;

                safeGetline("Новый email [" + target->email + "]: ", tmp);
                if (!tmp.empty()) target->email = tmp;

                string err = service.update(*target);
                if (err.empty()) {
                    cout << "Контакт обновлён.\n";
                } else {
                    cout << "Ошибка: " << err << "\n";
                }
            }
            // ===== 5. Поиск =====
            else if (choice == 5) {
                string query;
                safeGetline("Строка поиска (по ФИО и email): ", query);
                auto res = service.search(query);
                if (res.empty()) {
                    cout << "Ничего не найдено.\n";
                } else {
                    for (const auto& c : res) printContact(c);
                }
            }
            // ===== 0. Выход =====
            else if (choice == 0) {
                cout << "Выход из программы.\n";
            }
            // ===== Неверный выбор =====
            else {
                cout << "Неверный пункт меню. Попробуйте снова.\n";
            }

        } while (choice != 0);

    } catch (const exception& e) {
        cerr << "\nКритическая ошибка: " << e.what() << "\n";
        cerr << "Программа завершена аварийно.\n";
        return 1;
    } catch (...) {
        cerr << "\nНеизвестная ошибка. Программа завершена.\n";
        return 1;
    }

    return 0;
}
