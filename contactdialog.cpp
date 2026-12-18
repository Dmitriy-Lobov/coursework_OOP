#include "ContactDialog.h"
#include <QLabel>
#include <QFormLayout>
#include <QGroupBox>
#include <QMessageBox>
#include <QHBoxLayout>

ContactDialog::ContactDialog(const QString& mode, QWidget* parent)
    : QDialog(parent) {
    setWindowTitle(mode == "add" ? "Добавить контакт" : "Редактировать контакт");
    resize(500, 400);

    auto* mainLayout = new QVBoxLayout(this);

    // Форма с полями контакта
    auto* formLayout = new QFormLayout;

    m_lastNameEdit = new QLineEdit(this);
    m_firstNameEdit = new QLineEdit(this);
    m_middleNameEdit = new QLineEdit(this);
    m_addressEdit = new QLineEdit(this);
    m_birthDateEdit = new QDateEdit(this);
    m_birthDateEdit->setCalendarPopup(true);
    m_birthDateEdit->setDate(QDate::currentDate().addYears(-18));
    m_emailEdit = new QLineEdit(this);

    formLayout->addRow("Фамилия *:", m_lastNameEdit);
    formLayout->addRow("Имя *:", m_firstNameEdit);
    formLayout->addRow("Отчество:", m_middleNameEdit);
    formLayout->addRow("Адрес:", m_addressEdit);
    formLayout->addRow("Дата рождения:", m_birthDateEdit);
    formLayout->addRow("Email *:", m_emailEdit);

    mainLayout->addLayout(formLayout);

    // Группа для телефонов
    auto* phonesGroup = new QGroupBox("Телефоны", this);
    m_phonesLayout = new QVBoxLayout(phonesGroup);
    m_addPhoneBtn = new QPushButton("Добавить телефон", this);
    connect(m_addPhoneBtn, &QPushButton::clicked, this, [this]() {
        addPhoneRow();
    });

    mainLayout->addWidget(phonesGroup);
    mainLayout->addWidget(m_addPhoneBtn);

    // Кнопки OK/Cancel
    auto* buttonLayout = new QHBoxLayout;
    auto* okBtn = new QPushButton("OK", this);
    auto* cancelBtn = new QPushButton("Отмена", this);
    connect(okBtn, &QPushButton::clicked, this, &QDialog::accept);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    buttonLayout->addStretch();
    buttonLayout->addWidget(okBtn);
    buttonLayout->addWidget(cancelBtn);
    mainLayout->addLayout(buttonLayout);

    // Добавляем одну строку телефона по умолчанию
    addPhoneRow();
}

void ContactDialog::addPhoneRow(const Phone& phone) {
    PhoneRow row;
    row.isDeleted = false;  // ← Добавили флаг

    auto* rowLayout = new QHBoxLayout;

    row.typeCombo = new QComboBox(this);
    row.typeCombo->addItem("Рабочий");   // индекс 0 = Work
    row.typeCombo->addItem("Домашний");  // индекс 1 = Home
    row.typeCombo->addItem("Служебный"); // индекс 2 = Office

    // Устанавливаем тип телефона по индексу
    int typeIndex = 0;
    if (phone.type == PhoneType::Home) typeIndex = 1;
    else if (phone.type == PhoneType::Office) typeIndex = 2;
    row.typeCombo->setCurrentIndex(typeIndex);

    row.numberEdit = new QLineEdit(this);
    row.numberEdit->setText(QString::fromStdString(phone.number));
    row.numberEdit->setPlaceholderText("+7(XXX)XXXXXXX");

    row.removeBtn = new QPushButton("Удалить", this);
    int index = m_phoneRows.size();
    connect(row.removeBtn, &QPushButton::clicked, this, [this, index]() {
        removePhoneRow(index);
    });

    rowLayout->addWidget(row.typeCombo);
    rowLayout->addWidget(row.numberEdit);
    rowLayout->addWidget(row.removeBtn);

    m_phonesLayout->addLayout(rowLayout);
    m_phoneRows.push_back(row);
}

void ContactDialog::removePhoneRow(int index) {
    if (index < 0 || index >= (int)m_phoneRows.size()) return;
    if (m_phoneRows.size() <= 1) {
        QMessageBox::warning(this, "Внимание", "Нужен хотя бы один телефон");
        return;
    }
    // Просто помечаем как удалённый, не скрываем виджеты
    m_phoneRows[index].isDeleted = true;
    m_phoneRows[index].typeCombo->setEnabled(false);
    m_phoneRows[index].numberEdit->setEnabled(false);
    m_phoneRows[index].removeBtn->setEnabled(false);
}

Contact ContactDialog::getContact() const {
    Contact c;
    c.lastName = m_lastNameEdit->text().toStdString();
    c.firstName = m_firstNameEdit->text().toStdString();
    c.middleName = m_middleNameEdit->text().toStdString();
    c.address = m_addressEdit->text().toStdString();
    c.birthDate = m_birthDateEdit->date().toString("dd.MM.yyyy").toStdString();
    c.email = m_emailEdit->text().toStdString();

    for (const auto& row : m_phoneRows) {
        if (row.isDeleted) continue;  // ← Проверяем флаг вместо isVisible()
        if (row.numberEdit->text().trimmed().isEmpty()) continue;

        // Получаем тип по индексу (0=Work, 1=Home, 2=Office)
        PhoneType type = PhoneType::Work;
        if (row.typeCombo->currentIndex() == 1) type = PhoneType::Home;
        else if (row.typeCombo->currentIndex() == 2) type = PhoneType::Office;

        std::string number = row.numberEdit->text().toStdString();
        c.phones.emplace_back(type, number);
    }

    return c;
}

void ContactDialog::setContact(const Contact& contact) {
    m_lastNameEdit->setText(QString::fromStdString(contact.lastName));
    m_firstNameEdit->setText(QString::fromStdString(contact.firstName));
    m_middleNameEdit->setText(QString::fromStdString(contact.middleName));
    m_addressEdit->setText(QString::fromStdString(contact.address));
    if (!contact.birthDate.empty()) {
        m_birthDateEdit->setDate(QDate::fromString(
            QString::fromStdString(contact.birthDate), "dd.MM.yyyy"));
    }
    m_emailEdit->setText(QString::fromStdString(contact.email));

    // Очищаем телефоны
    m_phoneRows.clear();
    QLayoutItem* item;
    while ((item = m_phonesLayout->takeAt(0)) != nullptr) {
        if (item->widget()) delete item->widget();
        delete item;
    }

    // Добавляем телефоны из контакта
    if (contact.phones.empty()) {
        addPhoneRow();  // Хотя бы один пустой
    } else {
        for (const auto& phone : contact.phones) {
            addPhoneRow(phone);
        }
    }
}

void ContactDialog::accept() {
    if (m_lastNameEdit->text().trimmed().isEmpty() ||
        m_firstNameEdit->text().trimmed().isEmpty() ||
        m_emailEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Фамилия, имя и email обязательны для заполнения");
        return;
    }

    QDialog::accept();
}
