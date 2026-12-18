#include "contacttablemodel.h"
#include <algorithm>
#include <cctype>

const QStringList ContactTableModel::m_headers = {
    "ID", "Фамилия", "Имя", "Отчество", "Email", "Телефоны", "Дата рождения", "Адрес"
};

ContactTableModel::ContactTableModel(ContactService* service, QObject* parent)
    : QAbstractTableModel(parent), m_service(service) {
    refresh();
}

int ContactTableModel::rowCount(const QModelIndex&) const {
    return (int)m_contacts.size();
}

int ContactTableModel::columnCount(const QModelIndex&) const {
    return m_headers.size();
}

QVariant ContactTableModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() >= (int)m_contacts.size())
        return QVariant();
    if (role != Qt::DisplayRole && role != Qt::EditRole)
        return QVariant();

    const Contact& c = m_contacts[index.row()];
    switch (index.column()) {
        case 0: return c.id;
        case 1: return QString::fromStdString(c.lastName);
        case 2: return QString::fromStdString(c.firstName);
        case 3: return QString::fromStdString(c.middleName);
        case 4: return QString::fromStdString(c.email);
        case 5: {
            QString phones;
            for (size_t i = 0; i < c.phones.size(); ++i) {
                if (i > 0) phones += ", ";
                phones += QString::fromStdString(phoneTypeToString(c.phones[i].type));
                phones += ": ";
                phones += QString::fromStdString(c.phones[i].number);
            }
            return phones;
        }
        case 6: return QString::fromStdString(c.birthDate);
        case 7: return QString::fromStdString(c.address);
        default: return QVariant();
    }
}

QVariant ContactTableModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (orientation == Qt::Horizontal && role == Qt::DisplayRole &&
        section >= 0 && section < m_headers.size())
        return m_headers[section];
    return QVariant();
}

// Клик по заголовку колонки -> сохраняем параметр сортировки и пересобираем вид
void ContactTableModel::sort(int column, Qt::SortOrder order) {
    m_sortColumn = column;
    m_sortOrder = order;
    applyFilterAndSort();
    emit layoutChanged();
}

// Полная перезагрузка из сервиса (фильтр и сортировка сохраняются)
void ContactTableModel::refresh() {
    m_allContacts = m_service->getAll();
    applyFilterAndSort();
}

// Установка строки поиска
void ContactTableModel::setFilter(const QString& query) {
    m_filter = query.trimmed();
    applyFilterAndSort();
}

// Главная функция: из полного списка делаем видимый по фильтру, затем сортируем
void ContactTableModel::applyFilterAndSort() {
    beginResetModel();

    m_contacts.clear();

    QString needle = m_filter.toLower();
    for (const auto& c : m_allContacts) {
        if (needle.isEmpty()) {
            m_contacts.push_back(c);
            continue;
        }
        // Собираем в одну строку всё, по чему ищем: ФИО, email, телефоны
        std::string haystack = c.lastName + " " + c.firstName + " " +
                               c.middleName + " " + c.email;
        for (const auto& p : c.phones)
            haystack += " " + p.number;

        QString hay = QString::fromStdString(haystack).toLower();
        if (hay.contains(needle))
            m_contacts.push_back(c);
    }

    // Сортировка видимого списка, если колонка выбрана
    if (m_sortColumn >= 0) {
        std::stable_sort(m_contacts.begin(), m_contacts.end(),
            [this](const Contact& a, const Contact& b) {
                bool asc = (m_sortOrder == Qt::AscendingOrder);
                auto cmp = [&](const std::string& x, const std::string& y) {
                    QString sx = QString::fromStdString(x).toLower();
                    QString sy = QString::fromStdString(y).toLower();
                    return asc ? (sx < sy) : (sx > sy);
                };
                switch (m_sortColumn) {
                    case 0: return asc ? (a.id < b.id) : (a.id > b.id);
                    case 1: return cmp(a.lastName, b.lastName);
                    case 2: return cmp(a.firstName, b.firstName);
                    case 3: return cmp(a.middleName, b.middleName);
                    case 4: return cmp(a.email, b.email);
                    case 6: return cmp(a.birthDate, b.birthDate);
                    case 7: return cmp(a.address, b.address);
                    default: return false;
                }
            });
    }

    endResetModel();
}

Contact ContactTableModel::getContact(int row) const {
    if (row >= 0 && row < (int)m_contacts.size())
        return m_contacts[row];
    return Contact();
}
