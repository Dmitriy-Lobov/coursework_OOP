#include <QApplication>
#include <QSettings>
#include <QDebug>
#include <QTextCodec>
#include "ContactService.h"
#include "FileContactRepository.h"
#include "dbcontactrepository.h"
#include "mainwindow.h"
#include <memory>

// Фабрика репозиториев: создаёт нужный тип хранилища на основе config.ini
std::unique_ptr<IContactRepository> createRepository() {
    QSettings settings("config.ini", QSettings::IniFormat);
    QString storageType = settings.value("storage/type", "file").toString();

    if (storageType == "db") {
        // Создаём хранилище в базе данных
        auto dbRepo = std::make_unique<DbContactRepository>();

        QString driver = settings.value("storage/driver", "QSQLITE").toString();
        QString database = settings.value("storage/database", "phonebook.db").toString();
        QString host = settings.value("storage/host", "").toString();
        int port = settings.value("storage/port", 0).toInt();
        QString username = settings.value("storage/username", "").toString();
        QString password = settings.value("storage/password", "").toString();

        if (dbRepo->initialize(driver.toStdString(),
                               database.toStdString(),
                               host.toStdString(),
                               port,
                               username.toStdString(),
                               password.toStdString())) {
            qDebug() << "Подключено к базе данных:" << database;
            return dbRepo;
        } else {
            qCritical() << "Не удалось подключиться к БД, используем файл";
        }
    }

    // По умолчанию — файловое хранилище
    qDebug() << "Используется файловое хранилище: contacts.csv";
    return std::make_unique<FileContactRepository>("contacts.csv");
}

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    // Настраиваем кодировку для корректного отображения кириллицы
    QTextCodec::setCodecForLocale(QTextCodec::codecForName("UTF-8"));

    // Создаём репозиторий (файл или БД)
    auto repo = createRepository();
    ContactService service(repo.get());

    // Создаём и показываем главное окно
    MainWindow window(&service);
    window.show();

    return app.exec();
}
