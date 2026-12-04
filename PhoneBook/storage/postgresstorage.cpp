
#include "postgresstorage.h"
#include <QtSql>

PostgresStorage::PostgresStorage(const QString &host, int port,
                                 const QString &database,
                                 const QString &user,
                                 const QString &password)
    : m_host(host), m_port(port), m_database(database),
      m_user(user), m_password(password)
{
}

bool PostgresStorage::open()
{
    QSqlDatabase db = QSqlDatabase::addDatabase("QPSQL");
    db.setHostName(m_host);
    db.setPort(m_port);
    db.setDatabaseName(m_database);
    db.setUserName(m_user);
    db.setPassword(m_password);

    if (!db.open()) {
        m_error = db.lastError().text();
        return false;
    }

    QSqlQuery q;

    bool ok = q.exec("CREATE TABLE IF NOT EXISTS contacts ("
                     "id INTEGER PRIMARY KEY, "
                     "first_name TEXT NOT NULL, "
                     "last_name TEXT NOT NULL, "
                     "middle_name TEXT NOT NULL DEFAULT '', "
                     "address TEXT NOT NULL DEFAULT '', "
                     "birth_date DATE, "
                     "email TEXT NOT NULL)");

    ok = ok && q.exec("CREATE TABLE IF NOT EXISTS phones ("
                      "id SERIAL PRIMARY KEY, "
                      "contact_id INTEGER NOT NULL "
                      "REFERENCES contacts(id) ON DELETE CASCADE, "
                      "type TEXT NOT NULL, "
                      "number TEXT NOT NULL)");

    if (!ok) {
        m_error = q.lastError().text();
        return false;
    }

    return true;
}

bool PostgresStorage::load(std::vector<Contact> &contacts)
{
    contacts.clear();

    QSqlQuery q;

    if (!q.exec("SELECT id, first_name, last_name, middle_name, address, "
                "birth_date, email FROM contacts ORDER BY id")) {
        m_error = q.lastError().text();
        return false;
    }

    while (q.next()) {
        Contact c;

        c.id         = q.value(0).toInt();
        c.firstName  = q.value(1).toString().toStdString();
        c.lastName   = q.value(2).toString().toStdString();
        c.middleName = q.value(3).toString().toStdString();
        c.address    = q.value(4).toString().toStdString();

        QDate d = q.value(5).toDate();

        c.birthDate = d.isValid()
                ? d.toString("dd.MM.yyyy").toStdString()
                : "";

        c.email = q.value(6).toString().toStdString();

        contacts.push_back(c);
    }

    QSqlQuery pq;

    if (!pq.exec("SELECT contact_id, type, number FROM phones ORDER BY id")) {
        m_error = pq.lastError().text();
        return false;
    }

    while (pq.next()) {
        int contactId = pq.value(0).toInt();

        for (Contact &c : contacts) {
            if (c.id == contactId) {
                Phone p;

                p.type = phoneTypeFromString(
                            pq.value(1).toString().toStdString());

                p.number = pq.value(2).toString().toStdString();

                c.phones.push_back(p);
                break;
            }
        }
    }

    return true;
}

bool PostgresStorage::save(const std::vector<Contact> &contacts)
{
    QSqlDatabase db = QSqlDatabase::database();

    if (!db.transaction()) {
        m_error = db.lastError().text();
        return false;
    }

    QSqlQuery q;

    bool ok = q.exec("DELETE FROM contacts");

    if (!ok)
        m_error = q.lastError().text();

    QSqlQuery insContact;

    insContact.prepare("INSERT INTO contacts "
                       "(id, first_name, last_name, middle_name, "
                       "address, birth_date, email) "
                       "VALUES (?, ?, ?, ?, ?, ?, ?)");

    QSqlQuery insPhone;

    insPhone.prepare("INSERT INTO phones "
                     "(contact_id, type, number) VALUES (?, ?, ?)");

    for (std::size_t i = 0; ok && i < contacts.size(); ++i) {
        const Contact &c = contacts[i];

        QDate birth = QDate::fromString(
                    QString::fromStdString(c.birthDate),
                    "dd.MM.yyyy");

        insContact.bindValue(0, c.id);
        insContact.bindValue(1, QString::fromStdString(c.firstName));
        insContact.bindValue(2, QString::fromStdString(c.lastName));
        insContact.bindValue(3, QString::fromStdString(c.middleName));
        insContact.bindValue(4, QString::fromStdString(c.address));

        insContact.bindValue(5, birth.isValid()
                             ? QVariant(birth)
                             : QVariant(QVariant::Date));

        insContact.bindValue(6, QString::fromStdString(c.email));

        ok = insContact.exec();

        if (!ok) {
            m_error = insContact.lastError().text();
            break;
        }

        for (const Phone &p : c.phones) {
            insPhone.bindValue(0, c.id);

            insPhone.bindValue(1, QString::fromStdString(
                                   phoneTypeToString(p.type)));

            insPhone.bindValue(2, QString::fromStdString(p.number));

            ok = insPhone.exec();

            if (!ok) {
                m_error = insPhone.lastError().text();
                break;
            }
        }
    }

    if (ok)
        ok = db.commit();
    else
        db.rollback();

    return ok;
}
