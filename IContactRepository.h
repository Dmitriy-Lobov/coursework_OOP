#ifndef ICONTACTREPOSITORY_H
#define ICONTACTREPOSITORY_H

#include <vector>
#include "Contact.h"

// Интерфейс хранилища. Задача 1 — файл, задача 2 — БД.
class IContactRepository {
public:
    virtual ~IContactRepository() = default;

    virtual std::vector<Contact> getAll() = 0;
    virtual void add(const Contact& contact) = 0;
    virtual void remove(int id) = 0;
    virtual void update(const Contact& contact) = 0;
    virtual int  nextId() = 0;
};

#endif // ICONTACTREPOSITORY_H
