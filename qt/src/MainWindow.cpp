#include "MainWindow.h"

#include "AccountStore.h"

#include <QApplication>
#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDataStream>
#include <QFile>
#include <QFileDialog>
#include <QDateTime>
#include <QDir>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QMenu>
#include <QMenuBar>
#include <QPainter>
#include <QPixmap>
#include <QSoundEffect>
#include <QSettings>
#include <QScrollArea>
#include <QSlider>
#include <QSplitter>
#include <QSpinBox>
#include <QStatusBar>
#include <QTabWidget>
#include <QStyle>
#include <QTemporaryFile>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidget>
#include <QtMath>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent) {
    setWindowTitle("MicroSIP Universal");
    resize(900, 560);
    auto* accountsMenu = menuBar()->addMenu("Accounts");
    auto* editAccountAction = accountsMenu->addAction("Edit Account");
    auto* newAccountAction = accountsMenu->addAction("New Account");
    auto* removeAccountAction = accountsMenu->addAction("Remove Account");
    auto* soundSettingsAction = accountsMenu->addAction("Sound Settings");
    accountsMenu->addSeparator();
    auto* exportSettingsAction = accountsMenu->addAction("Export Settings");
    auto* importSettingsAction = accountsMenu->addAction("Import Settings");

    auto* central = new QWidget(this);
    auto* layout = new QHBoxLayout(central);
    auto* splitter = new QSplitter(central);
    layout->addWidget(splitter);

    auto* left = new QWidget(splitter);
    auto* leftLayout = new QVBoxLayout(left);
    m_accountList = new QListWidget(left);
    leftLayout->addWidget(m_accountList);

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
    auto* tabs = new QTabWidget(right);
    auto* phonePage = new QWidget(tabs);
    auto* phoneLayout = new QVBoxLayout(phonePage);
    auto* logPage = new QWidget(tabs);
    auto* logLayout = new QVBoxLayout(logPage);
    tabs->addTab(phonePage, "Dialer");
    tabs->addTab(logPage, "Call Log");
    rightLayout->addWidget(tabs);

    m_accountDialog = new QDialog(this);
    m_accountDialog->setWindowTitle("Account Settings");
    m_accountDialog->resize(520, 620);
    auto* accountDialogLayout = new QVBoxLayout(m_accountDialog);
    accountScroll->takeWidget();
    accountFormWidget->setParent(m_accountDialog);
    auto* accountDialogScroll = new QScrollArea(m_accountDialog);
    accountDialogScroll->setWidgetResizable(true);
    accountDialogScroll->setWidget(accountFormWidget);
    accountDialogLayout->addWidget(accountDialogScroll);
    m_register->setParent(m_accountDialog);
    auto* accountDialogButtons = new QHBoxLayout;
    m_cancelAccount = new QPushButton("Cancel", m_accountDialog);
    accountDialogButtons->addWidget(m_register);
    accountDialogButtons->addWidget(m_cancelAccount);
    accountDialogLayout->addLayout(accountDialogButtons);
    accountScroll->deleteLater();

    m_soundDialog = new QDialog(this);
    m_soundDialog->setWindowTitle("Sound Settings");
    m_soundDialog->resize(520, 320);
    auto* soundLayout = new QFormLayout(m_soundDialog);
    m_captureDevice = new QComboBox(m_soundDialog);
    m_playbackDevice = new QComboBox(m_soundDialog);
    m_captureDevice->addItem("Default microphone", -1);
    m_playbackDevice->addItem("Default speaker", -1);
    for (const auto& device : m_engine.captureDevices()) {
        m_captureDevice->addItem(device.second, device.first);
    }
    for (const auto& device : m_engine.playbackDevices()) {
        m_playbackDevice->addItem(device.second, device.first);
    }
    m_inputVolume = new QSlider(Qt::Horizontal, m_soundDialog);
    m_outputVolume = new QSlider(Qt::Horizontal, m_soundDialog);
    m_ringerVolume = new QSlider(Qt::Horizontal, m_soundDialog);
    m_inputVolume->setRange(0, 100);
    m_outputVolume->setRange(0, 100);
    m_ringerVolume->setRange(0, 100);
    soundLayout->addRow("Microphone", m_captureDevice);
    soundLayout->addRow("Speaker", m_playbackDevice);
    soundLayout->addRow("Microphone volume", m_inputVolume);
    soundLayout->addRow("Speaker volume", m_outputVolume);
    soundLayout->addRow("Ringer volume", m_ringerVolume);
    auto* soundButtons = new QHBoxLayout;
    auto* saveSound = new QPushButton("Save", m_soundDialog);
    auto* cancelSound = new QPushButton("Cancel", m_soundDialog);
    soundButtons->addWidget(saveSound);
    soundButtons->addWidget(cancelSound);
    soundLayout->addRow("", soundButtons);
    connect(saveSound, &QPushButton::clicked, this, [this]() {
        saveSoundSettings();
        m_soundDialog->accept();
    });
    connect(cancelSound, &QPushButton::clicked, m_soundDialog,
        &QDialog::reject);
    connect(m_inputVolume, &QSlider::valueChanged, &m_engine,
        &SipEngine::setInputVolume);
    connect(m_outputVolume, &QSlider::valueChanged, &m_engine,
        &SipEngine::setOutputVolume);
    connect(m_ringerVolume, &QSlider::valueChanged, this,
        [this](int volume) {
            if (m_ringer) {
                m_ringer->setVolume(volume / 100.0);
            }
        });

    createRingtone();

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
    m_call->setStyleSheet(
        "background-color:#1976D2; color:white; font-weight:bold;");
    m_answer->setStyleSheet(
        "background-color:#2E7D32; color:white; font-weight:bold;");
    m_hangup->setStyleSheet(
        "background-color:#C62828; color:white; font-weight:bold;");
    callButtons->addWidget(m_call);
    callButtons->addWidget(m_answer);
    callButtons->addWidget(m_hangup);
    phoneLayout->addLayout(dialForm);
    phoneLayout->addLayout(dialpad);
    phoneLayout->addLayout(callButtons);
    phoneLayout->addStretch();
    m_callLog = new QListWidget(logPage);
    m_callLog->setMinimumHeight(180);
    logLayout->addWidget(m_callLog);

    splitter->addWidget(left);
    splitter->addWidget(right);
    splitter->setStretchFactor(1, 2);
    setCentralWidget(central);

    connect(newAccountAction, &QAction::triggered, this, [this]() {
        SipAccount account;
        account.label = "New account";
        m_accounts.append(account);
        refreshAccountList();
        m_accountList->setCurrentRow(m_accounts.size() - 1);
        openAccountDialog();
    });
    connect(editAccountAction, &QAction::triggered, this,
        &MainWindow::openAccountDialog);
    connect(removeAccountAction, &QAction::triggered, this,
        &MainWindow::removeCurrentAccount);
    connect(soundSettingsAction, &QAction::triggered, this,
        &MainWindow::openSoundDialog);
    connect(exportSettingsAction, &QAction::triggered, this,
        &MainWindow::exportSettings);
    connect(importSettingsAction, &QAction::triggered, this,
        &MainWindow::importSettings);
    connect(m_accountList, &QListWidget::currentRowChanged, this,
        [this](int index) { populateAccount(index); });
    connect(m_register, &QPushButton::clicked, this, [this]() {
        if (registerCurrentAccount()) {
            m_accountDialog->accept();
        }
    });
    connect(m_cancelAccount, &QPushButton::clicked, m_accountDialog,
        &QDialog::reject);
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
        m_activeCallIncoming = false;
        m_activeCallConfirmed = false;
        m_activeCallLine = index >= 0 && index < m_accounts.size()
            ? m_accounts[index].label
            : "Unknown line";
        m_activeCallerId = "You";
        m_activeCallbackNumber = m_dialNumber->text();
        m_engine.makeCall(accountId, m_dialNumber->text());
    });
    connect(m_dialNumber, &QLineEdit::returnPressed,
        m_call, &QPushButton::click);
    connect(m_answer, &QPushButton::clicked, &m_engine,
        &SipEngine::answerCall);
    connect(m_hangup, &QPushButton::clicked, &m_engine,
        &SipEngine::hangupCall);

    connect(&m_engine, &SipEngine::registrationChanged, this,
        [this](int accountId, bool registered, const QString& reason) {
            const int index = m_accountIds.key(accountId, -1);
            if (index >= 0 && index < m_accountList->count()) {
                QListWidgetItem* item = m_accountList->item(index);
                item->setIcon(statusIcon(registered));
                item->setToolTip(registered
                    ? "Registered"
                    : "Not registered");
            }
            statusBar()->showMessage(
                registered ? "Registered" : "Registration failed: " + reason);
            Q_UNUSED(accountId);
        });
    connect(&m_engine, &SipEngine::callStateChanged, this,
        [this](const QString& state, const QString& remote) {
            if (state.compare("CONFIRMED", Qt::CaseInsensitive) == 0
                && !m_activeCallConfirmed) {
                m_activeCallConfirmed = true;
                addCallLogEntry(m_activeCallIncoming, m_activeCallLine,
                    m_activeCallerId, m_activeCallbackNumber);
            }
            if (state.compare("DISCONNECTED", Qt::CaseInsensitive) == 0) {
                stopRinger();
                m_activeCallConfirmed = false;
                m_activeCallLine.clear();
                m_activeCallerId.clear();
                m_activeCallbackNumber.clear();
            }
            m_callActive = state.compare("DISCONNECTED", Qt::CaseInsensitive) != 0;
            statusBar()->showMessage(state + " - " + remote);
        });
    connect(&m_engine, &SipEngine::incomingCall, this,
        [this](int accountId, const QString& remote) {
            startRinger();
            m_callActive = true;
            m_activeCallIncoming = true;
            m_activeCallConfirmed = false;
            const int accountIndex = m_accountIds.key(accountId, -1);
            const QString accountLabel = accountIndex >= 0
                ? m_accounts[accountIndex].label
                : "unknown account";
            m_activeCallLine = accountLabel;
            m_activeCallerId = callerIdFromRemote(remote);
            m_activeCallbackNumber = callbackNumberFromRemote(remote);
            const auto answer = QMessageBox::question(this, "Incoming call",
                "Answer call from " + remote + " on " + accountLabel + "?",
                QMessageBox::Yes | QMessageBox::No);
            if (answer == QMessageBox::Yes) {
                stopRinger();
                m_engine.answerCall();
            }
            else {
                stopRinger();
                m_engine.hangupCall();
            }
        });
    connect(&m_engine, &SipEngine::errorOccurred, this,
        [this](const QString& message) {
            statusBar()->showMessage(message);
        });

    QWidget::setTabOrder(m_label, m_server);
    QWidget::setTabOrder(m_server, m_proxy);
    QWidget::setTabOrder(m_proxy, m_username);
    QWidget::setTabOrder(m_username, m_domain);
    QWidget::setTabOrder(m_domain, m_authID);
    QWidget::setTabOrder(m_authID, m_password);
    QWidget::setTabOrder(m_password, m_showPassword);
    QWidget::setTabOrder(m_showPassword, m_displayName);
    QWidget::setTabOrder(m_displayName, m_voicemailNumber);
    QWidget::setTabOrder(m_voicemailNumber, m_dialingPrefix);
    QWidget::setTabOrder(m_dialingPrefix, m_dialPlan);
    QWidget::setTabOrder(m_dialPlan, m_hideCID);
    QWidget::setTabOrder(m_hideCID, m_srtp);
    QWidget::setTabOrder(m_srtp, m_transport);
    QWidget::setTabOrder(m_transport, m_publicAddr);
    QWidget::setTabOrder(m_publicAddr, m_registerRefresh);
    QWidget::setTabOrder(m_registerRefresh, m_keepAlive);
    QWidget::setTabOrder(m_keepAlive, m_publish);
    QWidget::setTabOrder(m_publish, m_allowRewrite);
    QWidget::setTabOrder(m_allowRewrite, m_ice);
    QWidget::setTabOrder(m_ice, m_disableSessionTimer);
    QWidget::setTabOrder(m_disableSessionTimer, m_register);
    QWidget::setTabOrder(m_register, m_cancelAccount);
    QWidget::setTabOrder(m_cancelAccount, m_label);

    loadAccounts();
    if (!m_engine.start()) {
        QMessageBox::critical(this, "PJSIP initialization failed",
            "The SIP engine could not be started.");
    }
    loadSoundSettings();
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
        auto* item = new QListWidgetItem(statusIcon(false), account.label);
        item->setToolTip("Not registered");
        m_accountList->addItem(item);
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

void MainWindow::openAccountDialog() {
    populateAccount(m_accountList->currentRow());
    m_accountDialog->show();
    m_accountDialog->raise();
    m_accountDialog->activateWindow();
}

void MainWindow::openSoundDialog() {
    loadSoundSettings();
    m_soundDialog->show();
    m_soundDialog->raise();
    m_soundDialog->activateWindow();
}

void MainWindow::removeCurrentAccount() {
    const int index = m_accountList->currentRow();
    if (index < 0 || index >= m_accounts.size()) {
        return;
    }
    unregisterAllAccounts();
    m_accounts.remove(index);
    AccountStore::save(m_accounts);
    refreshAccountList();
    registerAllAccounts();
}

void MainWindow::exportSettings() {
    const QString path = QFileDialog::getSaveFileName(
        this, "Export Settings", "", "MicroSIP Settings (*.json)");
    if (path.isEmpty()) {
        return;
    }

    QJsonArray accountArray;
    for (const SipAccount& account : m_accounts) {
        QJsonObject value;
        value["label"] = account.label;
        value["server"] = account.server;
        value["proxy"] = account.proxy;
        value["username"] = account.username;
        value["authID"] = account.authID;
        value["password"] = account.password;
        value["digest"] = account.digest;
        value["rememberPassword"] = account.rememberPassword;
        value["domain"] = account.domain;
        value["port"] = account.port;
        value["displayName"] = account.displayName;
        value["dialingPrefix"] = account.dialingPrefix;
        value["dialPlan"] = account.dialPlan;
        value["hideCID"] = account.hideCID;
        value["voicemailNumber"] = account.voicemailNumber;
        value["srtp"] = account.srtp;
        value["transport"] = account.transport;
        value["publicAddr"] = account.publicAddr;
        value["registerRefresh"] = account.registerRefresh;
        value["keepAlive"] = account.keepAlive;
        value["publish"] = account.publish;
        value["ice"] = account.ice;
        value["allowRewrite"] = account.allowRewrite;
        value["disableSessionTimer"] = account.disableSessionTimer;
        accountArray.append(value);
    }

    QSettings settings(QSettings::IniFormat, QSettings::UserScope,
        "MicroSIP", "MicroSIP Universal");
    QJsonObject sound;
    sound["captureDevice"] =
        settings.value("sound/captureDevice", -1).toInt();
    sound["playbackDevice"] =
        settings.value("sound/playbackDevice", -1).toInt();
    sound["inputVolume"] =
        settings.value("sound/inputVolume", 75).toInt();
    sound["outputVolume"] =
        settings.value("sound/outputVolume", 75).toInt();
    sound["ringerVolume"] =
        settings.value("sound/ringerVolume", 85).toInt();

    QJsonObject root;
    root["accounts"] = accountArray;
    root["sound"] = sound;
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::warning(this, "Export failed",
            "The settings file could not be written.");
        return;
    }
    file.write(QJsonDocument(root).toJson());
}

void MainWindow::importSettings() {
    const QString path = QFileDialog::getOpenFileName(
        this, "Import Settings", "", "MicroSIP Settings (*.json)");
    if (path.isEmpty()) {
        return;
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, "Import failed",
            "The settings file could not be read.");
        return;
    }
    QJsonParseError parseError;
    const QJsonDocument document =
        QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError
        || !document.isObject()) {
        QMessageBox::warning(this, "Import failed",
            "The settings file is not valid JSON.");
        return;
    }

    const QJsonObject root = document.object();
    const QJsonArray accountArray = root["accounts"].toArray();
    QVector<SipAccount> accounts;
    for (const QJsonValue& value : accountArray) {
        const QJsonObject accountObject = value.toObject();
        SipAccount account;
        account.label = accountObject["label"].toString();
        account.server = accountObject["server"].toString();
        account.proxy = accountObject["proxy"].toString();
        account.username = accountObject["username"].toString();
        account.authID = accountObject["authID"].toString();
        account.password = accountObject["password"].toString();
        account.digest = accountObject["digest"].toString();
        account.rememberPassword =
            accountObject["rememberPassword"].toBool(true);
        account.domain = accountObject["domain"].toString();
        account.port = accountObject["port"].toInt(5060);
        account.displayName = accountObject["displayName"].toString();
        account.dialingPrefix =
            accountObject["dialingPrefix"].toString();
        account.dialPlan = accountObject["dialPlan"].toString();
        account.hideCID = accountObject["hideCID"].toString();
        account.voicemailNumber =
            accountObject["voicemailNumber"].toString();
        account.srtp = accountObject["srtp"].toString();
        account.transport =
            accountObject["transport"].toString("udp");
        account.publicAddr = accountObject["publicAddr"].toString();
        account.registerRefresh =
            accountObject["registerRefresh"].toInt(300);
        account.keepAlive = accountObject["keepAlive"].toInt(15);
        account.publish = accountObject["publish"].toBool(false);
        account.ice = accountObject["ice"].toBool(false);
        account.allowRewrite =
            accountObject["allowRewrite"].toBool(false);
        account.disableSessionTimer =
            accountObject["disableSessionTimer"].toBool(false);
        accounts.append(account);
    }

    const QJsonObject sound = root["sound"].toObject();
    QSettings settings(QSettings::IniFormat, QSettings::UserScope,
        "MicroSIP", "MicroSIP Universal");
    settings.setValue("sound/captureDevice",
        sound["captureDevice"].toInt(-1));
    settings.setValue("sound/playbackDevice",
        sound["playbackDevice"].toInt(-1));
    settings.setValue("sound/inputVolume",
        sound["inputVolume"].toInt(75));
    settings.setValue("sound/outputVolume",
        sound["outputVolume"].toInt(75));
    settings.setValue("sound/ringerVolume",
        sound["ringerVolume"].toInt(85));
    settings.sync();

    unregisterAllAccounts();
    m_accounts = accounts;
    AccountStore::save(m_accounts);
    refreshAccountList();
    m_accountList->setCurrentRow(m_accounts.isEmpty() ? -1 : 0);
    loadSoundSettings();
    registerAllAccounts();
}

QIcon MainWindow::statusIcon(bool online) {
    QPixmap pixmap(12, 12);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setBrush(online ? QColor("#2E7D32") : QColor("#C62828"));
    painter.setPen(Qt::NoPen);
    painter.drawEllipse(1, 1, 10, 10);
    return QIcon(pixmap);
}

QString MainWindow::callerIdFromRemote(const QString& remote) {
    const int angle = remote.indexOf('<');
    if (angle > 0) {
        QString name = remote.left(angle).trimmed();
        name.remove('"');
        return name.isEmpty() ? "Unknown" : name;
    }
    return "Unknown";
}

QString MainWindow::callbackNumberFromRemote(const QString& remote) {
    QString value = remote;
    const int angle = value.indexOf('<');
    if (angle >= 0) {
        value = value.mid(angle + 1);
    }
    const int at = value.indexOf('@');
    if (at >= 0) {
        value = value.left(at);
    }
    value.remove("sip:", Qt::CaseInsensitive);
    value.remove('>');
    const int semicolon = value.indexOf(';');
    if (semicolon >= 0) {
        value = value.left(semicolon);
    }
    return value.trimmed();
}

void MainWindow::addCallLogEntry(bool incoming, const QString& line,
    const QString& callerId, const QString& callbackNumber) {
    const QIcon icon = style()->standardIcon(incoming
        ? QStyle::SP_ArrowDown
        : QStyle::SP_ArrowUp);
    const QString direction = incoming ? "Received" : "Answered";
    const QString time = QDateTime::currentDateTime().toString(
        "MMM d, hh:mm");
    const QString text = QString("%1 | %2 | Line: %3 | Caller ID: %4 | "
        "Callback: %5")
        .arg(direction, time, line, callerId, callbackNumber);
    m_callLog->insertItem(0, new QListWidgetItem(icon, text));
}

void MainWindow::createRingtone() {
    m_ringer = new QSoundEffect(this);
    m_ringer->setLoopCount(QSoundEffect::Infinite);
    m_ringtoneFile = new QTemporaryFile(
        QDir::tempPath() + "/microsip-ringtone-XXXXXX.wav", this);
    m_ringtoneFile->setAutoRemove(true);
    if (!m_ringtoneFile->open()) {
        return;
    }

    const int sampleRate = 16000;
    const int sampleCount = sampleRate;
    const int dataSize = sampleCount * sizeof(qint16);
    QDataStream stream(m_ringtoneFile);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream.writeRawData("RIFF", 4);
    stream << quint32(36 + dataSize);
    stream.writeRawData("WAVEfmt ", 8);
    stream << quint32(16) << quint16(1) << quint16(1)
           << quint32(sampleRate) << quint32(sampleRate * 2)
           << quint16(2) << quint16(16);
    stream.writeRawData("data", 4);
    stream << quint32(dataSize);
    for (int i = 0; i < sampleCount; ++i) {
        const double envelope = i < sampleRate / 10
            ? i / (sampleRate / 10.0)
            : 1.0;
        const double sample = qSin(2.0 * 3.14159265358979323846 * 880.0 * i / sampleRate)
            * envelope * 0.65;
        stream << qint16(sample * 32767);
    }
    m_ringtoneFile->flush();
    m_ringtoneFile->close();
    m_ringer->setSource(QUrl::fromLocalFile(m_ringtoneFile->fileName()));
}

void MainWindow::startRinger() {
    if (m_ringer && m_ringer->status() == QSoundEffect::Ready) {
        m_ringer->play();
    }
}

void MainWindow::stopRinger() {
    if (m_ringer) {
        m_ringer->stop();
    }
}

void MainWindow::loadSoundSettings() {
    QSettings settings(QSettings::IniFormat, QSettings::UserScope,
        "MicroSIP", "MicroSIP Universal");
    const int capture = settings.value("sound/captureDevice", -1).toInt();
    const int playback = settings.value("sound/playbackDevice", -1).toInt();
    const int input = settings.value("sound/inputVolume", 75).toInt();
    const int output = settings.value("sound/outputVolume", 75).toInt();
    const int ringer = settings.value("sound/ringerVolume", 85).toInt();

    m_captureDevice->setCurrentIndex(m_captureDevice->findData(capture));
    m_playbackDevice->setCurrentIndex(m_playbackDevice->findData(playback));
    m_inputVolume->setValue(input);
    m_outputVolume->setValue(output);
    m_ringerVolume->setValue(ringer);
    m_engine.setAudioDevices(capture, playback);
    m_engine.setInputVolume(input);
    m_engine.setOutputVolume(output);
    if (m_ringer) {
        m_ringer->setVolume(ringer / 100.0);
    }
}

void MainWindow::saveSoundSettings() {
    const int capture = m_captureDevice->currentData().toInt();
    const int playback = m_playbackDevice->currentData().toInt();
    const int input = m_inputVolume->value();
    const int output = m_outputVolume->value();
    const int ringer = m_ringerVolume->value();

    QSettings settings(QSettings::IniFormat, QSettings::UserScope,
        "MicroSIP", "MicroSIP Universal");
    settings.setValue("sound/captureDevice", capture);
    settings.setValue("sound/playbackDevice", playback);
    settings.setValue("sound/inputVolume", input);
    settings.setValue("sound/outputVolume", output);
    settings.setValue("sound/ringerVolume", ringer);
    settings.sync();

    m_engine.setAudioDevices(capture, playback);
    m_engine.setInputVolume(input);
    m_engine.setOutputVolume(output);
    if (m_ringer) {
        m_ringer->setVolume(ringer / 100.0);
    }
}
