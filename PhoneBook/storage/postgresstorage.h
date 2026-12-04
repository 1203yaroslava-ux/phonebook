
#pragma once
#include <QString>
#include "istorage.h"

class PostgresStorage : public IContactStorage
{
public:
    PostgresStorage(const QString &host, int port,
                    const QString &database,
                    const QString &user,
                    const QString &password);

    bool open();
    QString lastError() const { return m_error; }

    bool load(std::vector<Contact> &contacts) override;
    bool save(const std::vector<Contact> &contacts) override;

private:
    QString m_host;
    int m_port;
    QString m_database;
    QString m_user;
    QString m_password;
    QString m_error;
};
