#ifndef CONTACTSERVICE_H
#define CONTACTSERVICE_H

#include "IContactRepository.h"
#include "Validator.h"
#include <vector>
#include <string>

class ContactService {
public:
    explicit ContactService(IContactRepository* repo);

    std::vector<Contact> getAll();
    std::string add(Contact& c);       // Возвращает ошибку или ""
    void remove(int id);
    std::string update(Contact& c);    // Возвращает ошибку или ""
    std::vector<Contact> search(const std::string& query);

private:
    IContactRepository* m_repo;
};

#endif // CONTACTSERVICE_H
