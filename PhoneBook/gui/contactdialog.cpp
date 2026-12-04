
#include "contactdialog.h"
#include "core/validator.h"
#include <QtWidgets>

ContactDialog::ContactDialog(const Contact &contact, QWidget *parent)
    : QDialog(parent), m_result(contact)
{
    setWindowTitle(contact.id == 0
                   ? "Новый контакт"
                   : "Изменение контакта");

    m_last = new QLineEdit(QString::fromStdString(contact.lastName));
    m_first = new QLineEdit(QString::fromStdString(contact.firstName));
    m_middle = new QLineEdit(QString::fromStdString(contact.middleName));
    m_address = new QLineEdit(QString::fromStdString(contact.address));
    m_email = new QLineEdit(QString::fromStdString(contact.email));

    // Дата рождения необязательна
    m_hasBirth = new QCheckBox("Дата рождения");
    m_birth = new QDateEdit;

    m_birth->setDisplayFormat("dd.MM.yyyy");
    m_birth->setCalendarPopup(true);
    m_birth->setDateRange(QDate(1900, 1, 1),
                          QDate::currentDate().addDays(-1));

    QDate d = QDate::fromString(
                QString::fromStdString(contact.birthDate),
                "dd.MM.yyyy");

    m_hasBirth->setChecked(d.isValid());
    m_birth->setDate(d.isValid() ? d : QDate(2000, 1, 1));
    m_birth->setEnabled(d.isValid());

    connect(m_hasBirth, &QCheckBox::toggled,
            m_birth, &QWidget::setEnabled);

    // Таблица телефонных номеров
    m_phones = new QTableWidget(0, 2);

    m_phones->setHorizontalHeaderLabels(
                QStringList() << "Тип" << "Номер");

    m_phones->horizontalHeader()->setStretchLastSection(true);
    m_phones->setSelectionBehavior(QAbstractItemView::SelectRows);

    for (const Phone &p : contact.phones)
        addPhoneRow(p.type, QString::fromStdString(p.number));

    if (contact.phones.empty())
        addPhoneRow(PhoneType::Work, "");

    QPushButton *addPhoneBtn = new QPushButton("Добавить номер");
    QPushButton *delPhoneBtn = new QPushButton("Удалить номер");

    QHBoxLayout *phoneBtns = new QHBoxLayout;

    phoneBtns->addWidget(addPhoneBtn);
    phoneBtns->addWidget(delPhoneBtn);
    phoneBtns->addStretch();

    QDialogButtonBox *buttons =
            new QDialogButtonBox(QDialogButtonBox::Ok |
                                 QDialogButtonBox::Cancel);

    QGridLayout *lay = new QGridLayout;

    int r = 0;

    lay->addWidget(new QLabel("Фамилия *"), r, 0);
    lay->addWidget(m_last, r++, 1);

    lay->addWidget(new QLabel("Имя *"), r, 0);
    lay->addWidget(m_first, r++, 1);

    lay->addWidget(new QLabel("Отчество"), r, 0);
    lay->addWidget(m_middle, r++, 1);

    lay->addWidget(new QLabel("Адрес"), r, 0);
    lay->addWidget(m_address, r++, 1);

    lay->addWidget(m_hasBirth, r, 0);
    lay->addWidget(m_birth, r++, 1);

    lay->addWidget(new QLabel("E-mail *"), r, 0);
    lay->addWidget(m_email, r++, 1);

    lay->addWidget(new QLabel("Телефоны *"), r, 0, Qt::AlignTop);
    lay->addWidget(m_phones, r++, 1);

    lay->addLayout(phoneBtns, r++, 1);
    lay->addWidget(buttons, r, 0, 1, 2);

    setLayout(lay);
    resize(520, 480);

    connect(addPhoneBtn, &QPushButton::clicked,
            this, &ContactDialog::onAddPhone);

    connect(delPhoneBtn, &QPushButton::clicked,
            this, &ContactDialog::onRemovePhone);

    connect(buttons, &QDialogButtonBox::accepted,
            this, &ContactDialog::accept);

    connect(buttons, &QDialogButtonBox::rejected,
            this, &ContactDialog::reject);
}

void ContactDialog::addPhoneRow(PhoneType type,
                                const QString &number)
{
    int row = m_phones->rowCount();

    m_phones->insertRow(row);

    QComboBox *box = new QComboBox;

    box->addItem("Рабочий");
    box->addItem("Домашний");
    box->addItem("Служебный");

    box->setCurrentIndex(static_cast<int>(type));

    m_phones->setCellWidget(row, 0, box);
    m_phones->setItem(row, 1, new QTableWidgetItem(number));
}

void ContactDialog::onAddPhone()
{
    addPhoneRow(PhoneType::Work, "");
}

void ContactDialog::onRemovePhone()
{
    int row = m_phones->currentRow();

    if (row >= 0)
        m_phones->removeRow(row);
}

void ContactDialog::accept()
{
    Contact c;

    // При изменении контакта сохраняем его id
    c.id = m_result.id;

    c.lastName = m_last->text().toStdString();
    c.firstName = m_first->text().toStdString();
    c.middleName = m_middle->text().toStdString();
    c.address = m_address->text().toStdString();
    c.email = m_email->text().toStdString();

    c.birthDate = m_hasBirth->isChecked()
            ? m_birth->date().toString("dd.MM.yyyy").toStdString()
            : std::string();

    for (int row = 0; row < m_phones->rowCount(); ++row) {

        QComboBox *box = qobject_cast<QComboBox *>(
                    m_phones->cellWidget(row, 0));

        QTableWidgetItem *item = m_phones->item(row, 1);

        Phone p;

        p.type = static_cast<PhoneType>(box->currentIndex());

        p.number = item
                ? item->text().toStdString()
                : std::string();

        // Пустые строки пропускаем
        if (Validator::trim(p.number).empty())
            continue;

        c.phones.push_back(p);
    }

    std::string error;

    if (!Validator::checkContact(c, error)) {

        QMessageBox::warning(
                    this,
                    "Ошибка ввода",
                    QString::fromStdString(error));

        return;
    }

    m_result = c;

    QDialog::accept();
}
