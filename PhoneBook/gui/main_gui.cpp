
#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QMessageBox>
#include <QSettings>
#include <memory>

#include "core/phonebook.h"
#include "storage/filestorage.h"
#include "storage/postgresstorage.h"
#include "gui/mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    const QString dir = QCoreApplication::applicationDirPath();
    const QString iniPath = dir + "/phonebook.ini";

    // Создание файла настроек при первом запуске
    if (!QFile::exists(iniPath)) {
        QSettings init(iniPath, QSettings::IniFormat);

        init.setValue("storage/type", "file");
        init.setValue("file/path", "contacts.txt");

        init.setValue("postgres/host", "localhost");
        init.setValue("postgres/port", 5432);
        init.setValue("postgres/database", "phonebook");
        init.setValue("postgres/user", "postgres");
        init.setValue("postgres/password", "");

        init.sync();
    }

    QSettings cfg(iniPath, QSettings::IniFormat);

    const QString type = cfg.value("storage/type", "file")
            .toString().trimmed().toLower();

    std::unique_ptr<IContactStorage> storage;
    QString storageName;

    if (type == "postgres") {

        PostgresStorage *pg = new PostgresStorage(
            cfg.value("postgres/host", "localhost").toString(),
            cfg.value("postgres/port", 5432).toInt(),
            cfg.value("postgres/database", "phonebook").toString(),
            cfg.value("postgres/user", "postgres").toString(),
            cfg.value("postgres/password", "").toString());

        storage.reset(pg);

        if (!pg->open()) {
            QMessageBox::critical(
                nullptr,
                "Ошибка",
                "Не удалось подключиться к PostgreSQL:\n"
                + pg->lastError());

            return 1;
        }

        storageName = "PostgreSQL";

    } else {

        QString path = cfg.value("file/path", "contacts.txt")
                .toString();

        if (QDir::isRelativePath(path))
            path = dir + "/" + path;

        storage.reset(new FileStorage(path.toStdString()));

        storageName = "файл " + path;
    }

    PhoneBook book(storage.get());

    if (!book.load()) {
        QMessageBox::critical(
            nullptr,
            "Ошибка",
            "Не удалось прочитать данные");

        return 1;
    }

    MainWindow w(&book, storageName);

    w.resize(1100, 600);
    w.show();

    return app.exec();
}
