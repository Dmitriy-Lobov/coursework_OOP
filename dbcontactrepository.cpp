#include "DbContactRepository.h"
#include <QDebug>
#include <QVariant>

DbContactRepository::DbContactRepository() : m_nextId(1) {}

DbContactRepository::~DbContactRepository() {
    QString connName = m_db.connectionName();
    m_db.close();
    QSqlDatabase::removeDatabase(connName);
}

bool DbContactRepository::initialize(const std::string& driver,
                                     const std::string& database,
                                     const std::string& host,
                                     int port,
                                     const std::string& username,
                                     const std::string& password) {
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

void DbContactRepository::createTables() {
    QSqlQuery query(m_db);

    // Проверяем, какой драйвер используется
    bool isPostgres = m_db.driverName().contains("QPSQL", Qt::CaseInsensitive);

    if (isPostgres) {
        // Синтаксис PostgreSQL
        query.exec("CREATE TABLE IF NOT EXISTS contacts ("
                   "id SERIAL PRIMARY KEY, "
                   "last_name TEXT NOT NULL, "
                   "first_name TEXT NOT NULL, "
                   "middle_name TEXT, "
                   "address TEXT, "
                   "birth_date TEXT, "
                   "email TEXT NOT NULL)");

        query.exec("CREATE TABLE IF NOT EXISTS phones ("
                   "id SERIAL PRIMARY KEY, "
                   "contact_id INTEGER NOT NULL REFERENCES contacts(id) ON DELETE CASCADE, "
                   "type TEXT NOT NULL, "
                   "number TEXT NOT NULL)");
    } else {
        // Синтаксис SQLite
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
    }

    // Узнаём следующий свободный ID
    if (query.exec("SELECT MAX(id) FROM contacts") && query.next()) {
        int maxId = query.value(0).toInt();
        if (maxId >= m_nextId) {
            m_nextId = maxId + 1;
        }
    }
}

static PhoneType stringToPhoneTypeDb(const QString& s) {
    if (s == "Home") return PhoneType::Home;
    if (s == "Office") return PhoneType::Office;
    return PhoneType::Work;
}

Contact DbContactRepository::queryToContact(QSqlQuery& query) {
    Contact c;
    c.id = query.value("id").toInt();
    c.lastName = query.value("last_name").toString().toStdString();
    c.firstName = query.value("first_name").toString().toStdString();
    c.middleName = query.value("middle_name").toString().toStdString();
    c.address = query.value("address").toString().toStdString();
    c.birthDate = query.value("birth_date").toString().toStdString();
    c.email = query.value("email").toString().toStdString();

    QSqlQuery phoneQuery(m_db);
    phoneQuery.prepare("SELECT type, number FROM phones WHERE contact_id = :id");
    phoneQuery.bindValue(":id", c.id);

    if (!phoneQuery.exec()) {
        qCritical() << "Ошибка загрузки телефонов:" << phoneQuery.lastError().text();
    } else {
        while (phoneQuery.next()) {
            PhoneType type = stringToPhoneTypeDb(phoneQuery.value("type").toString());
            std::string number = phoneQuery.value("number").toString().toStdString();
            c.phones.emplace_back(type, number);
        }
    }

    return c;
}

std::vector<Contact> DbContactRepository::getAll() {
    std::vector<Contact> result;
    QSqlQuery query(m_db);

    if (!query.exec("SELECT * FROM contacts ORDER BY id")) {
        qCritical() << "Ошибка getAll:" << query.lastError().text();
        return result;
    }

    while (query.next()) {
        result.push_back(queryToContact(query));
    }
    return result;
}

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
        qCritical() << "SQL:" << query.lastQuery();
        return;
    }

    // Получаем ID вставленной записи
    int contactId = -1;
    bool isPostgres = m_db.driverName().contains("QPSQL", Qt::CaseInsensitive);

    if (isPostgres) {
        // PostgreSQL: используем RETURNING id
        QSqlQuery idQuery(m_db);
        idQuery.prepare("SELECT currval('contacts_id_seq')");
        if (idQuery.exec() && idQuery.next()) {
            contactId = idQuery.value(0).toInt();
        }
    } else {
        // SQLite: используем lastInsertId
        contactId = query.lastInsertId().toInt();
    }

    if (contactId < 0) {
        qCritical() << "Не удалось получить ID контакта";
        return;
    }

    // Добавляем телефоны
    QSqlQuery phoneQuery(m_db);
    phoneQuery.prepare("INSERT INTO phones (contact_id, type, number) "
                       "VALUES (:cid, :type, :num)");

    for (const auto& phone : contact.phones) {
        phoneQuery.bindValue(":cid", contactId);
        phoneQuery.bindValue(":type", QString::fromStdString(phoneTypeToString(phone.type)));
        phoneQuery.bindValue(":num", QString::fromStdString(phone.number));

        if (!phoneQuery.exec()) {
            qCritical() << "Ошибка добавления телефона:" << phoneQuery.lastError().text();
        }
    }

    if (contactId >= m_nextId) {
        m_nextId = contactId + 1;
    }
}

void DbContactRepository::remove(int id) {
    QSqlQuery query(m_db);
    query.prepare("DELETE FROM contacts WHERE id = :id");
    query.bindValue(":id", id);

    if (!query.exec()) {
        qCritical() << "Ошибка удаления:" << query.lastError().text();
    }
}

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

    if (!query.exec()) {
        qCritical() << "Ошибка обновления контакта:" << query.lastError().text();
        return;
    }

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
