#include "AccountStore.h"

#include <QSettings>

QVector<SipAccount> AccountStore::load() {
    QSettings settings(QSettings::IniFormat, QSettings::UserScope,
        "MicroSIP", "MicroSIP Universal");
    QVector<SipAccount> accounts;
    const int count = settings.beginReadArray("accounts");
    accounts.reserve(count);
    for (int i = 0; i < count; ++i) {
        settings.setArrayIndex(i);
        SipAccount account;
        account.label = settings.value("label").toString();
        account.server = settings.value("server").toString();
        account.proxy = settings.value("proxy").toString();
        account.username = settings.value("username").toString();
        account.password = settings.value("password").toString();
        account.domain = settings.value("domain").toString();
        account.port = settings.value("port", 5060).toInt();
        account.transport = settings.value("transport", "udp").toString();
        accounts.append(account);
    }
    settings.endArray();
    return accounts;
}

void AccountStore::save(const QVector<SipAccount>& accounts) {
    QSettings settings(QSettings::IniFormat, QSettings::UserScope,
        "MicroSIP", "MicroSIP Universal");
    settings.remove("accounts");
    settings.beginWriteArray("accounts", accounts.size());
    for (int i = 0; i < accounts.size(); ++i) {
        settings.setArrayIndex(i);
        const SipAccount& account = accounts[i];
        settings.setValue("label", account.label);
        settings.setValue("server", account.server);
        settings.setValue("proxy", account.proxy);
        settings.setValue("username", account.username);
        settings.setValue("password", account.password);
        settings.setValue("domain", account.domain);
        settings.setValue("port", account.port);
        settings.setValue("transport", account.transport);
    }
    settings.endArray();
    settings.sync();
}
