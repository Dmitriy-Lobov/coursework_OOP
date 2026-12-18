#ifndef CONTACTTABLEMODEL_H
#define CONTACTTABLEMODEL_H

#include <QAbstractTableModel>
#include "ContactService.h"
#include <vector>

// Модель для QTableView.
// Хранит полный список контактов (m_allContacts) и то, что сейчас видно (m_contacts).
// Фильтр и сортировка меняют только m_contacts — источник (сервис/БД/файл) не трогается.
class ContactTableModel : public QAbstractTableModel {
    Q_OBJECT
public:
    explicit ContactTableModel(ContactService* service, QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;

    // Разрешаем сортировку по клику на заголовок колонки
    void sort(int column, Qt::SortOrder order = Qt::AscendingOrder) override;

    // Перезагрузить все данные из сервиса (после add/update/remove)
    void refresh();

    // Установить строку поиска. Пустая строка = показать все.
    void setFilter(const QString& query);

    // Получить контакт по видимой строке таблицы (для редактирования/удаления)
    Contact getContact(int row) const;

private:
    // Пересобрать m_contacts из m_allContacts с учётом фильтра и сортировки
    void applyFilterAndSort();

    ContactService* m_service;
    std::vector<Contact> m_allContacts; // источник
    std::vector<Contact> m_contacts;    // что видно в таблице
    QString m_filter;                   // текущая строка поиска
    int m_sortColumn = -1;              // по какой колонке сортируем
    Qt::SortOrder m_sortOrder = Qt::AscendingOrder;

    static const QStringList m_headers;
};

#endif // CONTACTTABLEMODEL_H
