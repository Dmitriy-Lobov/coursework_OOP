#include "ContactService.h"
#include <algorithm>

ContactService::ContactService(IContactRepository* repo) : m_repo(repo) {}

std::vector<Contact> ContactService::getAll() {
    return m_repo->getAll();
}

// Добавление контакта с предварительной валидацией.
std::string ContactService::add(Contact& c) {
    std::string err = Validator::validate(c);
    if (!err.empty()) return err;
    m_repo->add(c);
    return "";
}

void ContactService::remove(int id) {
    m_repo->remove(id);
}

// Обновление контакта с предварительной валидацией
std::string ContactService::update(Contact& c) {
    std::string err = Validator::validate(c);
    if (!err.empty()) return err;
    m_repo->update(c);
    return "";
}

// Поиск по подстроке. Ищем в фамилии, имени, отчестве и email.
std::vector<Contact> ContactService::search(const std::string& query) {
    std::vector<Contact> result;
    auto all = m_repo->getAll();
    std::string q = query;
    // Приводим к нижнему регистру
    std::transform(q.begin(), q.end(), q.begin(), ::tolower);

    for (const auto& c : all) {
        std::string name = (c.lastName + " " + c.firstName + " " + c.middleName + " " + c.email);
        std::transform(name.begin(), name.end(), name.begin(), ::tolower);
        if (name.find(q) != std::string::npos)
            result.push_back(c);
    }
    return result;
}
