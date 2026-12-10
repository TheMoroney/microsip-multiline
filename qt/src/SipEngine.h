#pragma once

#include "Account.h"

#include <QHash>
#include <QMutex>
#include <QObject>
#include <QPair>
#include <QString>
#include <QVector>

#include <pjsua-lib/pjsua.h>

class SipEngine : public QObject {
    Q_OBJECT

public:
    explicit SipEngine(QObject* parent = nullptr);
    ~SipEngine() override;

    bool start();
    void stop();
    int registerAccount(const SipAccount& account);
    void unregisterAccount(int accountId);
    bool makeCall(int accountId, const QString& number);
    bool sendDtmf(const QString& digits);
    QVector<QPair<int, QString>> captureDevices() const;
    QVector<QPair<int, QString>> playbackDevices() const;
    bool setAudioDevices(int captureDevice, int playbackDevice);
    bool setInputVolume(int volume);
    bool setOutputVolume(int volume);
    void answerCall();
    void hangupCall();

signals:
    void registrationChanged(int accountId, bool registered, const QString& reason);
    void callStateChanged(const QString& state, const QString& remote);
    void incomingCall(int accountId, const QString& remote);
    void errorOccurred(const QString& message);

private:
    static void onRegistrationState(pjsua_acc_id accountId, pjsua_reg_info* info);
    static void onCallState(pjsua_call_id callId, pjsip_event* event);
    static void onIncomingCall(pjsua_acc_id accountId, pjsua_call_id callId,
        pjsip_rx_data* data);

    void handleRegistrationState(pjsua_acc_id accountId, pjsua_reg_info* info);
    void handleCallState(pjsua_call_id callId, pjsip_event* event);
    void handleIncomingCall(pjsua_acc_id accountId, pjsua_call_id callId,
        pjsip_rx_data* data);

    static SipEngine* s_instance;
    bool m_started = false;
    pjsua_call_id m_callId = PJSUA_INVALID_ID;
    pjsua_transport_id m_udpTransportId = PJSUA_INVALID_ID;
    pjsua_transport_id m_tcpTransportId = PJSUA_INVALID_ID;
    pjsua_transport_id m_tlsTransportId = PJSUA_INVALID_ID;
    QHash<int, SipAccount> m_accounts;
    QMutex m_mutex;
};
