#include "MainWindow.h"

#include "AccountStore.h"

#include <QApplication>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QSplitter>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QWidget>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent) {
    setWindowTitle("MicroSIP Universal");
    resize(900, 560);

    auto* central = new QWidget(this);
    auto* layout = new QHBoxLayout(central);
    auto* splitter = new QSplitter(central);
    layout->addWidget(splitter);

    auto* left = new QWidget(splitter);
    auto* leftLayout = new QVBoxLayout(left);
    m_accountList = new QListWidget(left);
    auto* addButton = new QPushButton("Add account", left);
    auto* removeButton = new QPushButton("Remove account", left);
    leftLayout->addWidget(m_accountList);
    leftLayout->addWidget(addButton);
    leftLayout->addWidget(removeButton);

    auto* right = new QWidget(splitter);
    auto* rightLayout = new QVBoxLayout(right);
    auto* accountForm = new QFormLayout;
    m_label = new QLineEdit(right);
    m_server = new QLineEdit(right);
    m_proxy = new QLineEdit(right);
    m_username = new QLineEdit(right);
    m_password = new QLineEdit(right);
    m_password->setEchoMode(QLineEdit::Password);
    m_domain = new QLineEdit(right);
    m_port = new QLineEdit(right);
    m_port->setText("5060");
    m_transport = new QLineEdit(right);
    m_transport->setText("udp");
    accountForm->addRow("Label", m_label);
    accountForm->addRow("Server", m_server);
    accountForm->addRow("Proxy", m_proxy);
    accountForm->addRow("Username", m_username);
    accountForm->addRow("Password", m_password);
    accountForm->addRow("Domain", m_domain);
    accountForm->addRow("Port", m_port);
    accountForm->addRow("Transport", m_transport);
    m_register = new QPushButton("Save and register", right);
    rightLayout->addLayout(accountForm);
    rightLayout->addWidget(m_register);

    auto* dialForm = new QFormLayout;
    m_dialNumber = new QLineEdit(right);
    dialForm->addRow("Number or SIP URI", m_dialNumber);

    auto* dialpad = new QGridLayout;
    const QStringList dialpadKeys = {
        "1", "2", "3",
        "4", "5", "6",
        "7", "8", "9",
        "*", "0", "#",
    };
    for (int i = 0; i < dialpadKeys.size(); ++i) {
        auto* key = new QPushButton(dialpadKeys[i], right);
        key->setMinimumHeight(42);
        const QString keyText = dialpadKeys[i];
        connect(key, &QPushButton::clicked, this, [this, keyText]() {
            if (m_callActive) {
                m_engine.sendDtmf(keyText);
            }
            else {
                m_dialNumber->insert(keyText);
            }
            m_dialNumber->setFocus();
        });
        dialpad->addWidget(key, i / 3, i % 3);
    }
    auto* backspace = new QPushButton("Backspace", right);
    backspace->setMinimumHeight(42);
    connect(backspace, &QPushButton::clicked, this, [this]() {
        m_dialNumber->backspace();
        m_dialNumber->setFocus();
    });
    dialpad->addWidget(backspace, 4, 0, 1, 3);

    auto* callButtons = new QHBoxLayout;
    m_call = new QPushButton("Call", right);
    m_answer = new QPushButton("Answer", right);
    m_hangup = new QPushButton("Hang up", right);
    callButtons->addWidget(m_call);
    callButtons->addWidget(m_answer);
    callButtons->addWidget(m_hangup);
    rightLayout->addLayout(dialForm);
    rightLayout->addLayout(dialpad);
    rightLayout->addLayout(callButtons);
    rightLayout->addStretch();

    splitter->addWidget(left);
    splitter->addWidget(right);
    splitter->setStretchFactor(1, 2);
    setCentralWidget(central);

    connect(addButton, &QPushButton::clicked, this, [this]() {
        SipAccount account;
        account.label = "New account";
        m_accounts.append(account);
        refreshAccountList();
        m_accountList->setCurrentRow(m_accounts.size() - 1);
    });
    connect(removeButton, &QPushButton::clicked, this, [this]() {
        const int index = m_accountList->currentRow();
        if (index < 0 || index >= m_accounts.size()) {
            return;
        }
        unregisterAllAccounts();
        m_accounts.remove(index);
        AccountStore::save(m_accounts);
        refreshAccountList();
        registerAllAccounts();
    });
    connect(m_accountList, &QListWidget::currentRowChanged, this,
        [this](int index) { populateAccount(index); });
    connect(m_register, &QPushButton::clicked, this,
        [this]() { registerCurrentAccount(); });
    connect(m_call, &QPushButton::clicked, this, [this]() {
        const int index = m_accountList->currentRow();
        const int accountId = m_accountIds.value(index, PJSUA_INVALID_ID);
        m_engine.makeCall(accountId, m_dialNumber->text());
    });
    connect(m_answer, &QPushButton::clicked, &m_engine,
        &SipEngine::answerCall);
    connect(m_hangup, &QPushButton::clicked, &m_engine,
        &SipEngine::hangupCall);

    connect(&m_engine, &SipEngine::registrationChanged, this,
        [this](int accountId, bool registered, const QString& reason) {
            statusBar()->showMessage(
                registered ? "Registered" : "Registration failed: " + reason);
            Q_UNUSED(accountId);
        });
    connect(&m_engine, &SipEngine::callStateChanged, this,
        [this](const QString& state, const QString& remote) {
            m_callActive = state.compare("DISCONNECTED", Qt::CaseInsensitive) != 0;
            statusBar()->showMessage(state + " - " + remote);
        });
    connect(&m_engine, &SipEngine::incomingCall, this,
        [this](int accountId, const QString& remote) {
            m_callActive = true;
            const int accountIndex = m_accountIds.key(accountId, -1);
            const QString accountLabel = accountIndex >= 0
                ? m_accounts[accountIndex].label
                : "unknown account";
            const auto answer = QMessageBox::question(this, "Incoming call",
                "Answer call from " + remote + " on " + accountLabel + "?",
                QMessageBox::Yes | QMessageBox::No);
            if (answer == QMessageBox::Yes) {
                m_engine.answerCall();
            }
            else {
                m_engine.hangupCall();
            }
        });
    connect(&m_engine, &SipEngine::errorOccurred, this,
        [this](const QString& message) {
            statusBar()->showMessage(message);
        });

    loadAccounts();
    if (!m_engine.start()) {
        QMessageBox::critical(this, "PJSIP initialization failed",
            "The SIP engine could not be started.");
    }
    registerAllAccounts();
}

void MainWindow::loadAccounts() {
    m_accounts = AccountStore::load();
    if (m_accounts.isEmpty()) {
        SipAccount account;
        account.label = "New account";
        m_accounts.append(account);
    }
    refreshAccountList();
    m_accountList->setCurrentRow(0);
}

void MainWindow::refreshAccountList() {
    m_accountList->clear();
    for (const SipAccount& account : m_accounts) {
        m_accountList->addItem(account.label);
    }
}

void MainWindow::populateAccount(int index) {
    if (index < 0 || index >= m_accounts.size()) {
        return;
    }
    const SipAccount& account = m_accounts[index];
    m_label->setText(account.label);
    m_server->setText(account.server);
    m_proxy->setText(account.proxy);
    m_username->setText(account.username);
    m_password->setText(account.password);
    m_domain->setText(account.domain);
    m_port->setText(QString::number(account.port));
    m_transport->setText(account.transport);
}

void MainWindow::saveCurrentAccount() {
    const int index = m_accountList->currentRow();
    if (index < 0 || index >= m_accounts.size()) {
        return;
    }
    SipAccount account;
    account.label = m_label->text();
    account.server = m_server->text();
    account.proxy = m_proxy->text();
    account.username = m_username->text();
    account.password = m_password->text();
    account.domain = m_domain->text();
    account.port = m_port->text().toInt();
    account.transport = m_transport->text().toLower();
    m_accounts[index] = account;
    AccountStore::save(m_accounts);
    refreshAccountList();
    m_accountList->setCurrentRow(index);
}

void MainWindow::registerCurrentAccount() {
    saveCurrentAccount();
    const int index = m_accountList->currentRow();
    if (index < 0 || index >= m_accounts.size()) {
        return;
    }
    if (m_accounts[index].username.isEmpty()
        || m_accounts[index].server.isEmpty()) {
        statusBar()->showMessage("Server and username are required.");
        return;
    }
    const int oldAccountId = m_accountIds.value(index, PJSUA_INVALID_ID);
    if (oldAccountId != PJSUA_INVALID_ID) {
        m_engine.unregisterAccount(oldAccountId);
    }
    const int accountId = m_engine.registerAccount(m_accounts[index]);
    if (accountId != PJSUA_INVALID_ID) {
        m_accountIds[index] = accountId;
    }
}

void MainWindow::registerAllAccounts() {
    for (int i = 0; i < m_accounts.size(); ++i) {
        if (m_accounts[i].username.isEmpty()
            || m_accounts[i].server.isEmpty()) {
            continue;
        }
        const int accountId = m_engine.registerAccount(m_accounts[i]);
        if (accountId != PJSUA_INVALID_ID) {
            m_accountIds[i] = accountId;
        }
    }
}

void MainWindow::unregisterAllAccounts() {
    for (int accountId : m_accountIds) {
        m_engine.unregisterAccount(accountId);
    }
    m_accountIds.clear();
}
