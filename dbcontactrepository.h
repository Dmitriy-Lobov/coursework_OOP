#ifndef DBCONTACTREPOSITORY_H
#define DBCONTACTREPOSITORY_H

#include "IContactRepository.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <string>

// Реализация хранилища через базу данных (SQLite или PostgreSQL через QtSql).
// Реализует тот же интерфейс IContactRepository, что и FileContactRepository,
// поэтому ContactService не знает, где именно хранятся данные.
class DbContactRepository : public IContactRepository {
public:
    DbContactRepository();
    ~DbContactRepository() override;

    // Инициализация БД: подключение и создание таблиц
    bool initialize(const std::string& driver,
                    const std::string& database,
                    const std::string& host = "",
                    int port = 0,
                    const std::string& username = "",
                    const std::string& password = "");

    std::vector<Contact> getAll() override;
    void add(const Contact& contact) override;
    void remove(int id) override;
    void update(const Contact& contact) override;
    int nextId() override;

private:
    QSqlDatabase m_db;
    int m_nextId;

    void createTables();
    Contact queryToContact(QSqlQuery& query);
};

#endif // DBCONTACTREPOSITORY_H
