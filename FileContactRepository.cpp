#include "FileContactRepository.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>

FileContactRepository::FileContactRepository(const std::string& filename)
    : m_filename(filename), m_nextId(1) {
    load();
}

FileContactRepository::~FileContactRepository() {
    save();
}

// Загрузка из CSV-файла
void FileContactRepository::load() {
    m_contacts.clear();
    std::ifstream in(m_filename);
    if (!in.is_open()) return;

    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        std::istringstream iss(line);
        std::string token;

        Contact c;
        std::vector<std::string> tokens;
        while (std::getline(iss, token, ';'))
            tokens.push_back(token);

        if (tokens.size() < 8) continue;

        c.id         = std::stoi(tokens[0]);
        c.lastName   = tokens[1];
        c.firstName  = tokens[2];
        c.middleName = tokens[3];
        c.address    = tokens[4];
        c.birthDate  = tokens[5];
        c.email      = tokens[6];

        // Телефоны: Work:+7...,Home:8...
        std::string phonesStr = tokens[7];
        std::istringstream pss(phonesStr);
        std::string ptoken;
        while (std::getline(pss, ptoken, ',')) {
            size_t pos = ptoken.find(':');
            if (pos != std::string::npos) {
                PhoneType t = stringToPhoneType(ptoken.substr(0, pos));
                std::string num = ptoken.substr(pos + 1);
                c.phones.emplace_back(t, num);
            }
        }

        m_contacts.push_back(c);
        if (c.id >= m_nextId) m_nextId = c.id + 1;
    }
}

// Сохранение в CSV
void FileContactRepository::save() {
    std::ofstream out(m_filename);
    if (!out.is_open()) {
        std::cerr << "Ошибка: не удалось открыть файл " << m_filename << "\n";
        return;
    }

    for (const auto& c : m_contacts) {
        out << c.id << ';'
            << c.lastName << ';'
            << c.firstName << ';'
            << c.middleName << ';'
            << c.address << ';'
            << c.birthDate << ';'
            << c.email << ';';

        for (size_t i = 0; i < c.phones.size(); ++i) {
            if (i > 0) out << ',';
            out << phoneTypeToString(c.phones[i].type) << ':' << c.phones[i].number;
        }
        out << '\n';
    }
    out.flush();
    if (out.fail()) {
        std::cerr << "Ошибка записи в файл\n";
    }
}

void FileContactRepository::saveImmediately() {
    save();
}

std::vector<Contact> FileContactRepository::getAll() {
    return m_contacts;
}

void FileContactRepository::add(const Contact& contact) {
    Contact c = contact;
    c.id = m_nextId++;
    m_contacts.push_back(c);
    saveImmediately();
}

// Удаляем контакт с нужным ID из вектора
void FileContactRepository::remove(int id) {
    m_contacts.erase(
        std::remove_if(m_contacts.begin(), m_contacts.end(),
                       [id](const Contact& c){ return c.id == id; }),
        m_contacts.end());
    saveImmediately();
}

// Находим контакт по ID и заменяем его
void FileContactRepository::update(const Contact& contact) {
    for (auto& c : m_contacts) {
        if (c.id == contact.id) {
            c = contact;
            break;
        }
    }
    saveImmediately();
}

int FileContactRepository::nextId() {
    return m_nextId;
}
