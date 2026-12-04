
#include "mainwindow.h"
#include "contactdialog.h"
#include <QtWidgets>
#include <QDate>

namespace {

class DateItem : public QTableWidgetItem
{
public:
    explicit DateItem(const QString &text)
        : QTableWidgetItem(text) {}

    bool operator<(const QTableWidgetItem &other) const override
    {
        return QDate::fromString(text(), "dd.MM.yyyy")
             < QDate::fromString(other.text(), "dd.MM.yyyy");
    }
};

QString typeName(PhoneType t)
{
    switch (t) {
    case PhoneType::Work:
        return "Рабочий";
    case PhoneType::Home:
        return "Домашний";
    default:
        return "Служебный";
    }
}

} // namespace

MainWindow::MainWindow(PhoneBook *book,
                       const QString &storageName,
                       QWidget *parent)
    : QMainWindow(parent), m_book(book)
{
    setWindowTitle("Телефонный справочник (" + storageName + ")");

    m_search = new QLineEdit;

    m_search->setPlaceholderText(
                "Поиск по ФИО, e-mail, адресу, телефону");

    m_search->setClearButtonEnabled(true);

    QPushButton *addBtn = new QPushButton("Добавить");
    QPushButton *editBtn = new QPushButton("Изменить");
    QPushButton *delBtn = new QPushButton("Удалить");

    m_table = new QTableWidget;

    m_table->setColumnCount(7);

    m_table->setHorizontalHeaderLabels(QStringList()
        << "Фамилия"
        << "Имя"
        << "Отчество"
        << "Дата рождения"
        << "E-mail"
        << "Адрес"
        << "Телефоны");

    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    m_table->horizontalHeader()->setStretchLastSection(true);

    QHBoxLayout *topLay = new QHBoxLayout;

    topLay->addWidget(m_search, 1);
    topLay->addWidget(addBtn);
    topLay->addWidget(editBtn);
    topLay->addWidget(delBtn);

    QVBoxLayout *mainLay = new QVBoxLayout;

    mainLay->addLayout(topLay);
    mainLay->addWidget(m_table);

    QWidget *central = new QWidget;

    central->setLayout(mainLay);
    setCentralWidget(central);

    connect(addBtn, &QPushButton::clicked,
            this, &MainWindow::onAdd);

    connect(editBtn, &QPushButton::clicked,
            this, &MainWindow::onEdit);

    connect(delBtn, &QPushButton::clicked,
            this, &MainWindow::onDelete);

    connect(m_search, &QLineEdit::textChanged,
            this, &MainWindow::onSearchChanged);

    connect(m_table, &QTableWidget::cellDoubleClicked,
            this, &MainWindow::onEdit);

    // После сортировки повторно применяем поиск
    connect(m_table->horizontalHeader(),
            &QHeaderView::sortIndicatorChanged,
            this, [this]() {
        onSearchChanged(m_search->text());
    });

    fillTable();
}

void MainWindow::fillTable()
{
    m_table->setSortingEnabled(false);
    m_table->setRowCount(0);

    const std::vector<Contact> &list = m_book->contacts();

    m_table->setRowCount(int(list.size()));

    for (int row = 0; row < int(list.size()); ++row) {

        const Contact &c = list[row];

        QStringList phones;

        for (const Phone &p : c.phones)
            phones << typeName(p.type) + ": "
                      + QString::fromStdString(p.number);

        QList<QTableWidgetItem *> items;

        items << new QTableWidgetItem(
                     QString::fromStdString(c.lastName))

              << new QTableWidgetItem(
                     QString::fromStdString(c.firstName))

              << new QTableWidgetItem(
                     QString::fromStdString(c.middleName))

              << new DateItem(
                     QString::fromStdString(c.birthDate))

              << new QTableWidgetItem(
                     QString::fromStdString(c.email))

              << new QTableWidgetItem(
                     QString::fromStdString(c.address))

              << new QTableWidgetItem(
                     phones.join("; "));

        for (int col = 0; col < items.size(); ++col) {

            items[col]->setData(Qt::UserRole, c.id);

            m_table->setItem(row, col, items[col]);
        }
    }

    m_table->setSortingEnabled(true);
    m_table->resizeColumnsToContents();

    onSearchChanged(m_search->text());
}

int MainWindow::currentId() const
{
    int row = m_table->currentRow();

    if (row < 0 || !m_table->item(row, 0))
        return -1;

    return m_table->item(row, 0)
            ->data(Qt::UserRole).toInt();
}

void MainWindow::onAdd()
{
    ContactDialog dlg(Contact(), this);

    if (dlg.exec() != QDialog::Accepted)
        return;

    std::string error;

    if (!m_book->add(dlg.contact(), error)) {

        QMessageBox::warning(
                    this,
                    "Ошибка",
                    QString::fromStdString(error));

        return;
    }

    fillTable();
}

void MainWindow::onEdit()
{
    int id = currentId();

    const Contact *old = m_book->find(id);

    if (!old) {

        QMessageBox::information(
                    this,
                    "Изменение",
                    "Выберите контакт в таблице.");

        return;
    }

    ContactDialog dlg(*old, this);

    if (dlg.exec() != QDialog::Accepted)
        return;

    std::string error;

    if (!m_book->update(id, dlg.contact(), error)) {

        QMessageBox::warning(
                    this,
                    "Ошибка",
                    QString::fromStdString(error));

        return;
    }

    fillTable();
}

void MainWindow::onDelete()
{
    int id = currentId();

    if (id < 0) {

        QMessageBox::information(
                    this,
                    "Удаление",
                    "Выберите контакт в таблице.");

        return;
    }

    if (QMessageBox::question(
                this,
                "Удаление",
                "Удалить выбранный контакт?")
            != QMessageBox::Yes)
        return;

    if (!m_book->remove(id))
        QMessageBox::warning(
                    this,
                    "Ошибка",
                    "Не удалось удалить контакт");

    fillTable();
}

// Поиск по всем столбцам без учёта регистра
void MainWindow::onSearchChanged(const QString &text)
{
    for (int row = 0; row < m_table->rowCount(); ++row) {

        bool match = text.isEmpty();

        for (int col = 0;
             col < m_table->columnCount() && !match;
             ++col)

            match = m_table->item(row, col)
                    ->text().contains(text, Qt::CaseInsensitive);

        m_table->setRowHidden(row, !match);
    }
}
