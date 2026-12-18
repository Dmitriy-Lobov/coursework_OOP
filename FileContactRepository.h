#ifndef FILECONTACTREPOSITORY_H
#define FILECONTACTREPOSITORY_H

#include "IContactRepository.h"
#include <string>

class FileContactRepository : public IContactRepository {
public:
    explicit FileContactRepository(const std::string& filename);
    ~FileContactRepository() override;

    std::vector<Contact> getAll() override;
    void add(const Contact& contact) override;
    void remove(int id) override;
    void update(const Contact& contact) override;
    int  nextId() override;

private:
    std::string m_filename;
    std::vector<Contact> m_contacts;
    int m_nextId;

    void load();   // Загрузить из файла
    void save();   // Сохранить в файл
    void saveImmediately();  // Немедленное сохранение на диск
};

#endif // FILECONTACTREPOSITORY_H
