#include "dbcontactrepository.h"
#include <QDebug>
#include <QVariant>

DbContactRepository::DbContactRepository() : m_nextId(1) {}

DbContactRepository::~DbContactRepository() {
    if (m_db.isOpen()) {
        m_db.close();
    }
    // Удаляем соединение из пула Qt
    QString connName = m_db.connectionName();
    QSqlDatabase::removeDatabase(connName);
}

// Подключение к БД и создание таблиц
bool DbContactRepository::initialize(const std::string& driver,
                                     const std::string& database,
                                     const std::string& host,
                                     int port,
                                     const std::string& username,
                                     const std::string& password) {
    // Создаём уникальное имя соединения
    m_db = QSqlDatabase::addDatabase(QString::fromStdString(driver), "phonebook_connection");

    if (!host.empty()) {
        m_db.setHostName(QString::fromStdString(host));
    }
    if (port > 0) {
        m_db.setPort(port);
    }
    if (!username.empty()) {
        m_db.setUserName(QString::fromStdString(username));
    }
    if (!password.empty()) {
        m_db.setPassword(QString::fromStdString(password));
    }
    m_db.setDatabaseName(QString::fromStdString(database));

    if (!m_db.open()) {
        qCritical() << "Не удалось открыть БД:" << m_db.lastError().text();
        return false;
    }

    createTables();
    return true;
}

// Создание таблиц contacts и phones
void DbContactRepository::createTables() {
    QSqlQuery query(m_db);

    query.exec("CREATE TABLE IF NOT EXISTS contacts ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT, "
               "last_name TEXT NOT NULL, "
               "first_name TEXT NOT NULL, "
               "middle_name TEXT, "
               "address TEXT, "
               "birth_date TEXT, "
               "email TEXT NOT NULL)");

    query.exec("CREATE TABLE IF NOT EXISTS phones ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT, "
               "contact_id INTEGER NOT NULL, "
               "type TEXT NOT NULL, "
               "number TEXT NOT NULL, "
               "FOREIGN KEY(contact_id) REFERENCES contacts(id) ON DELETE CASCADE)");

    // Узнаём следующий свободный ID
    if (query.exec("SELECT MAX(id) FROM contacts") && query.next()) {
        int maxId = query.value(0).toInt();
        if (maxId >= m_nextId) {
            m_nextId = maxId + 1;
        }
    }
}

// Преобразуем строку типа телефона в PhoneType
static PhoneType stringToPhoneTypeDb(const QString& s) {
    if (s == "Home") return PhoneType::Home;
    if (s == "Office") return PhoneType::Office;
    return PhoneType::Work;
}

// Преобразуем запись запроса в объект Contact
Contact DbContactRepository::queryToContact(QSqlQuery& query) {
    Contact c;
    c.id = query.value("id").toInt();
    c.lastName = query.value("last_name").toString().toStdString();
    c.firstName = query.value("first_name").toString().toStdString();
    c.middleName = query.value("middle_name").toString().toStdString();
    c.address = query.value("address").toString().toStdString();
    c.birthDate = query.value("birth_date").toString().toStdString();
    c.email = query.value("email").toString().toStdString();

    // Загружаем телефоны этого контакта
    QSqlQuery phoneQuery(m_db);
    phoneQuery.prepare("SELECT type, number FROM phones WHERE contact_id = :id");
    phoneQuery.bindValue(":id", c.id);
    phoneQuery.exec();

    while (phoneQuery.next()) {
        PhoneType type = stringToPhoneTypeDb(phoneQuery.value("type").toString());
        std::string number = phoneQuery.value("number").toString().toStdString();
        c.phones.emplace_back(type, number);
    }

    return c;
}

// Получить все контакты
std::vector<Contact> DbContactRepository::getAll() {
    std::vector<Contact> result;
    QSqlQuery query(m_db);
    query.exec("SELECT * FROM contacts ORDER BY id");

    while (query.next()) {
        result.push_back(queryToContact(query));
    }
    return result;
}

// Добавить контакт (в две таблицы: contacts и phones)
void DbContactRepository::add(const Contact& contact) {
    QSqlQuery query(m_db);
    query.prepare("INSERT INTO contacts (last_name, first_name, middle_name, "
                  "address, birth_date, email) "
                  "VALUES (:ln, :fn, :mn, :addr, :bd, :email)");
    query.bindValue(":ln", QString::fromStdString(contact.lastName));
    query.bindValue(":fn", QString::fromStdString(contact.firstName));
    query.bindValue(":mn", QString::fromStdString(contact.middleName));
    query.bindValue(":addr", QString::fromStdString(contact.address));
    query.bindValue(":bd", QString::fromStdString(contact.birthDate));
    query.bindValue(":email", QString::fromStdString(contact.email));

    if (!query.exec()) {
        qCritical() << "Ошибка добавления контакта:" << query.lastError().text();
        return;
    }

    int contactId = query.lastInsertId().toInt();

    // Добавляем телефоны
    QSqlQuery phoneQuery(m_db);
    phoneQuery.prepare("INSERT INTO phones (contact_id, type, number) "
                       "VALUES (:cid, :type, :num)");

    for (const auto& phone : contact.phones) {
        phoneQuery.bindValue(":cid", contactId);
        phoneQuery.bindValue(":type", QString::fromStdString(phoneTypeToString(phone.type)));
        phoneQuery.bindValue(":num", QString::fromStdString(phone.number));
        phoneQuery.exec();
    }

    if (contactId >= m_nextId) {
        m_nextId = contactId + 1;
    }
}

// Удалить контакт (телефоны удалятся автоматически через ON DELETE CASCADE)
void DbContactRepository::remove(int id) {
    QSqlQuery query(m_db);
    query.prepare("DELETE FROM contacts WHERE id = :id");
    query.bindValue(":id", id);
    query.exec();
}

// Обновить контакт: удаляем старые телефоны и вставляем новые
void DbContactRepository::update(const Contact& contact) {
    QSqlQuery query(m_db);
    query.prepare("UPDATE contacts SET last_name=:ln, first_name=:fn, "
                  "middle_name=:mn, address=:addr, birth_date=:bd, email=:email "
                  "WHERE id=:id");
    query.bindValue(":ln", QString::fromStdString(contact.lastName));
    query.bindValue(":fn", QString::fromStdString(contact.firstName));
    query.bindValue(":mn", QString::fromStdString(contact.middleName));
    query.bindValue(":addr", QString::fromStdString(contact.address));
    query.bindValue(":bd", QString::fromStdString(contact.birthDate));
    query.bindValue(":email", QString::fromStdString(contact.email));
    query.bindValue(":id", contact.id);
    query.exec();

    // Удаляем старые телефоны
    QSqlQuery delPhone(m_db);
    delPhone.prepare("DELETE FROM phones WHERE contact_id = :id");
    delPhone.bindValue(":id", contact.id);
    delPhone.exec();

    // Вставляем новые
    QSqlQuery insPhone(m_db);
    insPhone.prepare("INSERT INTO phones (contact_id, type, number) "
                     "VALUES (:cid, :type, :num)");
    for (const auto& phone : contact.phones) {
        insPhone.bindValue(":cid", contact.id);
        insPhone.bindValue(":type", QString::fromStdString(phoneTypeToString(phone.type)));
        insPhone.bindValue(":num", QString::fromStdString(phone.number));
        insPhone.exec();
    }
}

int DbContactRepository::nextId() {
    return m_nextId;
}
