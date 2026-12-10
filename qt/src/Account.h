#pragma once

#include <QString>

struct SipAccount {
    QString label;
    QString server;
    QString proxy;
    QString username;
    QString password;
    QString domain;
    int port = 5060;
    QString transport = "udp";

    bool operator==(const SipAccount& other) const {
        return label == other.label
            && server == other.server
            && proxy == other.proxy
            && username == other.username
            && password == other.password
            && domain == other.domain
            && port == other.port
            && transport == other.transport;
    }
};
