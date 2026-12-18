#ifndef CONTACTDIALOG_H
#define CONTACTDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QDateEdit>
#include <QComboBox>
#include <QPushButton>
#include <QVBoxLayout>
#include "Contact.h"

// Диалог для добавления или редактирования контакта.
// Содержит поля для всех данных контакта и список телефонов.
class ContactDialog : public QDialog {
    Q_OBJECT
public:
    // mode: "add" для добавления, "edit" для редактирования
    explicit ContactDialog(const QString& mode, QWidget* parent = nullptr);

    // Получить заполненный контакт из полей диалога
    Contact getContact() const;

    // Заполнить поля диалога данными контакта (для режима редактирования)
    void setContact(const Contact& contact);

private:
    QLineEdit* m_lastNameEdit;
    QLineEdit* m_firstNameEdit;
    QLineEdit* m_middleNameEdit;
    QLineEdit* m_addressEdit;
    QDateEdit* m_birthDateEdit;
    QLineEdit* m_emailEdit;

    // Динамический список телефонов
    QWidget* m_phonesWidget;
    QVBoxLayout* m_phonesLayout;
    QPushButton* m_addPhoneBtn;

    struct PhoneRow {
        QComboBox* typeCombo;
        QLineEdit* numberEdit;
        QPushButton* removeBtn;
        bool isDeleted = false;
    };
    std::vector<PhoneRow> m_phoneRows;

    void addPhoneRow(const Phone& phone = Phone());
    void removePhoneRow(int index);
    void accept() override;
};

#endif // CONTACTDIALOG_H
