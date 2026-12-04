
#pragma once
#include <QMainWindow>
#include "core/phonebook.h"

class QTableWidget;
class QLineEdit;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(PhoneBook *book,
               const QString &storageName,
               QWidget *parent = nullptr);

private slots:
    void onAdd();
    void onEdit();
    void onDelete();
    void onSearchChanged(const QString &text);

private:
    void fillTable();
    int currentId() const;

    PhoneBook *m_book;
    QTableWidget *m_table;
    QLineEdit *m_search;
};
