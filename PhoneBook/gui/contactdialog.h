
#pragma once
#include <QDialog>
#include "core/contact.h"

class QLineEdit;
class QDateEdit;
class QCheckBox;
class QTableWidget;

class ContactDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ContactDialog(const Contact &contact,
                           QWidget *parent = nullptr);

    Contact contact() const { return m_result; }

protected:
    void accept() override;

private slots:
    void onAddPhone();
    void onRemovePhone();

private:
    void addPhoneRow(PhoneType type, const QString &number);

    QLineEdit *m_last;
    QLineEdit *m_first;
    QLineEdit *m_middle;
    QLineEdit *m_address;
    QLineEdit *m_email;

    QCheckBox *m_hasBirth;
    QDateEdit *m_birth;
    QTableWidget *m_phones;

    Contact m_result;
};
