#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTableView>
#include <QLineEdit>
#include <QPushButton>
#include <QComboBox>
#include "ContactService.h"
#include "contacttablemodel.h"

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(ContactService* service, QWidget* parent = nullptr);

private slots:
    void onAddContact();
    void onEditContact();
    void onDeleteContact();
    void onSearch();

private:
    void setupUI();
    void loadContacts();

    ContactService* m_service;
    ContactTableModel* m_model;
    QTableView* m_tableView;
    QLineEdit* m_searchEdit;
    QComboBox* m_storageCombo;
};

#endif // MAINWINDOW_H
