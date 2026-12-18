#include "mainwindow.h"
#include "contactdialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QLabel>
#include <QMessageBox>
#include <QHeaderView>
#include <QSettings>

MainWindow::MainWindow(ContactService* service, QWidget* parent)
    : QMainWindow(parent), m_service(service) {
    setupUI();
    loadContacts();
}

void MainWindow::setupUI() {
    auto* centralWidget = new QWidget(this);
    auto* mainLayout = new QVBoxLayout(centralWidget);

    // Панель управления
    auto* controlPanel = new QGroupBox("Управление", this);
    auto* controlLayout = new QHBoxLayout(controlPanel);

    auto* addBtn = new QPushButton("Добавить", this);
    auto* editBtn = new QPushButton("Редактировать", this);
    auto* deleteBtn = new QPushButton("Удалить", this);

    connect(addBtn, &QPushButton::clicked, this, &MainWindow::onAddContact);
    connect(editBtn, &QPushButton::clicked, this, &MainWindow::onEditContact);
    connect(deleteBtn, &QPushButton::clicked, this, &MainWindow::onDeleteContact);

    controlLayout->addWidget(addBtn);
    controlLayout->addWidget(editBtn);
    controlLayout->addWidget(deleteBtn);
    controlLayout->addStretch();

    mainLayout->addWidget(controlPanel);

    // Панель поиска
    auto* searchPanel = new QGroupBox("Поиск", this);
    auto* searchLayout = new QHBoxLayout(searchPanel);

    searchLayout->addWidget(new QLabel("Поиск:", this));
    m_searchEdit = new QLineEdit(this);
    connect(m_searchEdit, &QLineEdit::returnPressed, this, &MainWindow::onSearch);
    m_searchEdit->setPlaceholderText("Введите фамилию, имя или email...");

    auto* searchBtn = new QPushButton("Найти", this);
    connect(searchBtn, &QPushButton::clicked, this, &MainWindow::onSearch);

    searchLayout->addWidget(m_searchEdit);
    searchLayout->addWidget(searchBtn);
    mainLayout->addWidget(searchPanel);

    // Таблица контактов
    m_model = new ContactTableModel(m_service, this);
    m_tableView = new QTableView(this);
    m_tableView->setModel(m_model);
    m_tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableView->setSortingEnabled(true);  // Включаем сортировку по клику на заголовок
    m_tableView->horizontalHeader()->setStretchLastSection(true);
    m_tableView->verticalHeader()->setVisible(false);

    mainLayout->addWidget(m_tableView);

    setCentralWidget(centralWidget);
    setWindowTitle("Телефонный справочник");
    resize(900, 600);
}

void MainWindow::loadContacts() {
    m_model->refresh();
}

void MainWindow::onAddContact() {
    ContactDialog dialog("add", this);
    if (dialog.exec() == QDialog::Accepted) {
        Contact contact = dialog.getContact();
        std::string err = m_service->add(contact);
        if (err.empty()) {
            loadContacts();
        } else {
            QMessageBox::warning(this, "Ошибка", QString::fromStdString(err));
        }
    }
}

void MainWindow::onEditContact() {
    QModelIndex index = m_tableView->currentIndex();
    if (!index.isValid()) {
        QMessageBox::information(this, "Внимание", "Выберите контакт для редактирования");
        return;
    }

    Contact contact = m_model->getContact(index.row());
    ContactDialog dialog("edit", this);
    dialog.setContact(contact);

    if (dialog.exec() == QDialog::Accepted) {
        Contact updatedContact = dialog.getContact();
        updatedContact.id = contact.id;  // Сохраняем ID
        std::string err = m_service->update(updatedContact);
        if (err.empty()) {
            loadContacts();
        } else {
            QMessageBox::warning(this, "Ошибка", QString::fromStdString(err));
        }
    }
}

void MainWindow::onDeleteContact() {
    QModelIndex index = m_tableView->currentIndex();
    if (!index.isValid()) {
        QMessageBox::information(this, "Внимание", "Выберите контакт для удаления");
        return;
    }

    Contact contact = m_model->getContact(index.row());
    QMessageBox::StandardButton reply = QMessageBox::question(
        this, "Подтверждение",
        QString("Удалить контакт %1 %2?").arg(
            QString::fromStdString(contact.lastName),
            QString::fromStdString(contact.firstName)),
        QMessageBox::Yes | QMessageBox::No);

    if (reply == QMessageBox::Yes) {
        m_service->remove(contact.id);
        loadContacts();
    }
}

void MainWindow::onSearch() {
    m_model->setFilter(m_searchEdit->text());
}
