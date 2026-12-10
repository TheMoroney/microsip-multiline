#pragma once

#include "Account.h"
#include "SipEngine.h"

#include <QHash>
#include <QLineEdit>
#include <QListWidget>
#include <QMainWindow>
#include <QPushButton>
#include <QVector>

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    void loadAccounts();
    void refreshAccountList();
    void populateAccount(int index);
    void saveCurrentAccount();
    void registerCurrentAccount();
    void registerAllAccounts();
    void unregisterAllAccounts();

    SipEngine m_engine;
    QVector<SipAccount> m_accounts;
    QHash<int, int> m_accountIds;
    bool m_callActive = false;

    QListWidget* m_accountList = nullptr;
    QLineEdit* m_label = nullptr;
    QLineEdit* m_server = nullptr;
    QLineEdit* m_proxy = nullptr;
    QLineEdit* m_username = nullptr;
    QLineEdit* m_password = nullptr;
    QLineEdit* m_domain = nullptr;
    QLineEdit* m_port = nullptr;
    QLineEdit* m_transport = nullptr;
    QLineEdit* m_dialNumber = nullptr;
    QPushButton* m_register = nullptr;
    QPushButton* m_call = nullptr;
    QPushButton* m_answer = nullptr;
    QPushButton* m_hangup = nullptr;
};
