#include "MainWindow.h"

#include "AccountStore.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QScrollArea>
#include <QSplitter>
#include <QSpinBox>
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
    auto* accountFormWidget = new QWidget(right);
    auto* accountForm = new QFormLayout(accountFormWidget);
    m_label = new QLineEdit(right);
    m_server = new QLineEdit(right);
    m_proxy = new QLineEdit(right);
    m_username = new QLineEdit(right);
    m_authID = new QLineEdit(right);
    m_password = new QLineEdit(right);
    m_password->setEchoMode(QLineEdit::Password);
    m_showPassword = new QCheckBox("Show password", right);
    m_domain = new QLineEdit(right);
    m_displayName = new QLineEdit(right);
    m_voicemailNumber = new QLineEdit(right);
    m_dialingPrefix = new QLineEdit(right);
    m_dialPlan = new QLineEdit(right);
    m_hideCID = new QComboBox(right);
    m_hideCID->addItem("Disabled", "");
    m_hideCID->addItem("Soft", "soft");
    m_hideCID->addItem("Hard", "hard");
    m_srtp = new QComboBox(right);
    m_srtp->addItem("Disabled", "");
    m_srtp->addItem("Optional SRTP (RTP/AVP)", "optional");
    m_srtp->addItem("Mandatory SRTP (RTP/SAVP)", "mandatory");
    m_srtp->addItem("DTLS-SRTP/SRTP", "dtls-sdes");
    m_srtp->addItem("DTLS-SRTP", "dtls");
    m_transport = new QComboBox(right);
    m_transport->addItem("UDP", "udp");
    m_transport->addItem("TCP", "tcp");
    m_transport->addItem("UDP+TCP", "");
    m_transport->addItem("TLS", "tls");
    m_publicAddr = new QComboBox(right);
    m_publicAddr->setEditable(true);
    m_publicAddr->addItem("Auto");
    m_registerRefresh = new QSpinBox(right);
    m_registerRefresh->setRange(1, 3600);
    m_registerRefresh->setValue(300);
    m_keepAlive = new QSpinBox(right);
    m_keepAlive->setRange(0, 3600);
    m_keepAlive->setValue(15);
    m_publish = new QCheckBox("Publish presence", right);
    m_ice = new QCheckBox("Enable ICE", right);
    m_allowRewrite = new QCheckBox("Allow address rewrite", right);
    m_disableSessionTimer =
        new QCheckBox("Disable SIP session timer", right);
    accountForm->addRow("Account Name", m_label);
    accountForm->addRow("SIP Server", m_server);
    accountForm->addRow("SIP Proxy", m_proxy);
    accountForm->addRow("Username", m_username);
    accountForm->addRow("Domain", m_domain);
    accountForm->addRow("Login", m_authID);
    accountForm->addRow("Password", m_password);
    accountForm->addRow("", m_showPassword);
    accountForm->addRow("Display Name", m_displayName);
    accountForm->addRow("Voicemail Number", m_voicemailNumber);
    accountForm->addRow("Dialing Prefix", m_dialingPrefix);
    accountForm->addRow("Dial Plan", m_dialPlan);
    accountForm->addRow("Hide Caller ID", m_hideCID);
    accountForm->addRow("Media Encryption", m_srtp);
    accountForm->addRow("Transport", m_transport);
    accountForm->addRow("Public Address", m_publicAddr);
    auto* refreshWidget = new QWidget(right);
    auto* refreshLayout = new QHBoxLayout(refreshWidget);
    refreshLayout->setContentsMargins(0, 0, 0, 0);
    refreshLayout->addWidget(m_registerRefresh);
    refreshLayout->addWidget(new QLabel("Keep-Alive", refreshWidget));
    refreshLayout->addWidget(m_keepAlive);
    accountForm->addRow("Register Refresh", refreshWidget);
    accountForm->addRow("Publish Presence", m_publish);
    accountForm->addRow("Allow IP Rewrite", m_allowRewrite);
    accountForm->addRow("ICE", m_ice);
    accountForm->addRow("Disable Session Timers",
        m_disableSessionTimer);
    auto* accountScroll = new QScrollArea(right);
    accountScroll->setWidgetResizable(true);
    accountScroll->setWidget(accountFormWidget);
    accountScroll->setMinimumHeight(300);
    m_register = new QPushButton("Save and register", right);
    m_editAccount = new QPushButton("Edit account", right);
    rightLayout->addWidget(m_editAccount);

    m_accountDialog = new QDialog(this);
    m_accountDialog->setWindowTitle("Account Settings");
    m_accountDialog->resize(520, 620);
    auto* accountDialogLayout = new QVBoxLayout(m_accountDialog);
    accountScroll->takeWidget();
    accountFormWidget->setParent(m_accountDialog);
    accountDialogLayout->addWidget(accountFormWidget);
    m_register->setParent(m_accountDialog);
    auto* accountDialogButtons = new QHBoxLayout;
    m_cancelAccount = new QPushButton("Cancel", m_accountDialog);
    accountDialogButtons->addWidget(m_register);
    accountDialogButtons->addWidget(m_cancelAccount);
    accountDialogLayout->addLayout(accountDialogButtons);
    accountScroll->deleteLater();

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
    connect(m_register, &QPushButton::clicked, this, [this]() {
        if (registerCurrentAccount()) {
            m_accountDialog->accept();
        }
    });
    connect(m_cancelAccount, &QPushButton::clicked, m_accountDialog,
        &QDialog::reject);
    connect(m_editAccount, &QPushButton::clicked, this, [this]() {
        populateAccount(m_accountList->currentRow());
        m_accountDialog->show();
        m_accountDialog->raise();
        m_accountDialog->activateWindow();
    });
    connect(m_accountDialog, &QDialog::rejected, this, [this]() {
        populateAccount(m_accountList->currentRow());
    });
    connect(m_showPassword, &QCheckBox::toggled, this,
        [this](bool checked) {
            m_password->setEchoMode(checked
                ? QLineEdit::Normal
                : QLineEdit::Password);
        });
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
    m_authID->setText(account.authID);
    m_password->setText(account.password);
    m_domain->setText(account.domain);
    m_displayName->setText(account.displayName);
    m_voicemailNumber->setText(account.voicemailNumber);
    m_dialingPrefix->setText(account.dialingPrefix);
    m_dialPlan->setText(account.dialPlan);
    m_hideCID->setCurrentIndex(m_hideCID->findData(account.hideCID));
    m_srtp->setCurrentIndex(m_srtp->findData(account.srtp));
    m_transport->setCurrentIndex(m_transport->findData(account.transport));
    m_publicAddr->setEditText(account.publicAddr.isEmpty()
        ? "Auto"
        : account.publicAddr);
    m_registerRefresh->setValue(account.registerRefresh);
    m_keepAlive->setValue(account.keepAlive);
    m_publish->setChecked(account.publish);
    m_ice->setChecked(account.ice);
    m_allowRewrite->setChecked(account.allowRewrite);
    m_disableSessionTimer->setChecked(account.disableSessionTimer);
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
    account.authID = m_authID->text();
    account.password = m_password->text();
    account.domain = m_domain->text();
    account.displayName = m_displayName->text();
    account.voicemailNumber = m_voicemailNumber->text();
    account.dialingPrefix = m_dialingPrefix->text();
    account.dialPlan = m_dialPlan->text();
    account.hideCID = m_hideCID->currentData().toString();
    account.srtp = m_srtp->currentData().toString();
    account.transport = m_transport->currentData().toString();
    account.publicAddr = m_publicAddr->currentText().trimmed();
    if (account.publicAddr.compare("Auto", Qt::CaseInsensitive) == 0) {
        account.publicAddr.clear();
    }
    account.registerRefresh = m_registerRefresh->value();
    account.keepAlive = m_keepAlive->value();
    account.publish = m_publish->isChecked();
    account.ice = m_ice->isChecked();
    account.allowRewrite = m_allowRewrite->isChecked();
    account.disableSessionTimer = m_disableSessionTimer->isChecked();
    m_accounts[index] = account;
    AccountStore::save(m_accounts);
    refreshAccountList();
    m_accountList->setCurrentRow(index);
}

bool MainWindow::registerCurrentAccount() {
    saveCurrentAccount();
    const int index = m_accountList->currentRow();
    if (index < 0 || index >= m_accounts.size()) {
        return false;
    }
    if (m_accounts[index].username.isEmpty()
        || m_accounts[index].server.isEmpty()) {
        statusBar()->showMessage("Server and username are required.");
        return false;
    }
    const int oldAccountId = m_accountIds.value(index, PJSUA_INVALID_ID);
    if (oldAccountId != PJSUA_INVALID_ID) {
        m_engine.unregisterAccount(oldAccountId);
    }
    const int accountId = m_engine.registerAccount(m_accounts[index]);
    if (accountId != PJSUA_INVALID_ID) {
        m_accountIds[index] = accountId;
    }
    return accountId != PJSUA_INVALID_ID;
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
