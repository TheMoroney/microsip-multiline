#pragma once

#include "Account.h"
#include "SipEngine.h"

#include <QHash>
#include <QLineEdit>
#include <QListWidget>
#include <QMainWindow>
#include <QPushButton>
#include <QVector>

class QCheckBox;
class QComboBox;
class QDialog;
class QIcon;
class QSpinBox;
class QSlider;
class QSoundEffect;
class QTemporaryFile;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    void loadAccounts();
    void refreshAccountList();
    void populateAccount(int index);
    void saveCurrentAccount();
    bool registerCurrentAccount();
    void registerAllAccounts();
    void unregisterAllAccounts();
    void loadSoundSettings();
    void saveSoundSettings();
    void openAccountDialog();
    void openSoundDialog();
    void removeCurrentAccount();
    void exportSettings();
    void importSettings();
    void createRingtone();
    void startRinger();
    void stopRinger();
    void addCallLogEntry(bool incoming, const QString& line,
        const QString& callerId, const QString& callbackNumber);
    static QIcon statusIcon(bool online);
    static QString callerIdFromRemote(const QString& remote);
    static QString callbackNumberFromRemote(const QString& remote);

    SipEngine m_engine;
    QVector<SipAccount> m_accounts;
    QHash<int, int> m_accountIds;
    bool m_callActive = false;

    QListWidget* m_accountList = nullptr;
    QListWidget* m_callLog = nullptr;
    QLineEdit* m_label = nullptr;
    QLineEdit* m_server = nullptr;
    QLineEdit* m_proxy = nullptr;
    QLineEdit* m_username = nullptr;
    QLineEdit* m_authID = nullptr;
    QLineEdit* m_password = nullptr;
    QLineEdit* m_domain = nullptr;
    QLineEdit* m_displayName = nullptr;
    QLineEdit* m_voicemailNumber = nullptr;
    QLineEdit* m_dialingPrefix = nullptr;
    QLineEdit* m_dialPlan = nullptr;
    QComboBox* m_hideCID = nullptr;
    QComboBox* m_srtp = nullptr;
    QComboBox* m_transport = nullptr;
    QComboBox* m_publicAddr = nullptr;
    QSpinBox* m_registerRefresh = nullptr;
    QSpinBox* m_keepAlive = nullptr;
    QCheckBox* m_publish = nullptr;
    QCheckBox* m_ice = nullptr;
    QCheckBox* m_allowRewrite = nullptr;
    QCheckBox* m_disableSessionTimer = nullptr;
    QCheckBox* m_showPassword = nullptr;
    QDialog* m_accountDialog = nullptr;
    QDialog* m_soundDialog = nullptr;
    QPushButton* m_cancelAccount = nullptr;
    QComboBox* m_captureDevice = nullptr;
    QComboBox* m_playbackDevice = nullptr;
    QSlider* m_inputVolume = nullptr;
    QSlider* m_outputVolume = nullptr;
    QSlider* m_ringerVolume = nullptr;
    QSoundEffect* m_ringer = nullptr;
    QTemporaryFile* m_ringtoneFile = nullptr;
    QLineEdit* m_dialNumber = nullptr;
    QPushButton* m_register = nullptr;
    QPushButton* m_call = nullptr;
    QPushButton* m_answer = nullptr;
    QPushButton* m_hangup = nullptr;
    bool m_activeCallIncoming = false;
    bool m_activeCallConfirmed = false;
    QString m_activeCallLine;
    QString m_activeCallerId;
    QString m_activeCallbackNumber;
};
