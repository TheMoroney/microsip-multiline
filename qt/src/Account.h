#pragma once

#include <QString>

struct SipAccount {
    QString label;
    QString server;
    QString proxy;
    QString username;
    QString authID;
    QString password;
    QString digest;
    bool rememberPassword = true;
    QString domain;
    int port = 5060;
    QString displayName;
    QString dialingPrefix;
    QString dialPlan;
    QString hideCID;
    QString voicemailNumber;
    QString srtp;
    QString transport = "udp";
    QString publicAddr;
    int registerRefresh = 300;
    int keepAlive = 15;
    bool publish = false;
    bool ice = false;
    bool allowRewrite = false;
    bool disableSessionTimer = false;

    bool operator==(const SipAccount& other) const {
        return label == other.label
            && server == other.server
            && proxy == other.proxy
            && username == other.username
            && authID == other.authID
            && password == other.password
            && digest == other.digest
            && rememberPassword == other.rememberPassword
            && domain == other.domain
            && port == other.port
            && displayName == other.displayName
            && dialingPrefix == other.dialingPrefix
            && dialPlan == other.dialPlan
            && hideCID == other.hideCID
            && voicemailNumber == other.voicemailNumber
            && srtp == other.srtp
            && transport == other.transport
            && publicAddr == other.publicAddr
            && registerRefresh == other.registerRefresh
            && keepAlive == other.keepAlive
            && publish == other.publish
            && ice == other.ice
            && allowRewrite == other.allowRewrite
            && disableSessionTimer == other.disableSessionTimer;
    }
};
