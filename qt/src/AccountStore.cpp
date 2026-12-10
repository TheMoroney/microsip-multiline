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
        account.authID = settings.value("authID").toString();
        account.password = settings.value("password").toString();
        account.digest = settings.value("digest").toString();
        account.rememberPassword =
            settings.value("rememberPassword", true).toBool();
        account.domain = settings.value("domain").toString();
        account.port = settings.value("port", 5060).toInt();
        account.displayName = settings.value("displayName").toString();
        account.dialingPrefix = settings.value("dialingPrefix").toString();
        account.dialPlan = settings.value("dialPlan").toString();
        account.hideCID = settings.value("hideCID").toString();
        account.voicemailNumber =
            settings.value("voicemailNumber").toString();
        account.srtp = settings.value("srtp").toString();
        account.transport = settings.value("transport", "udp").toString();
        account.publicAddr = settings.value("publicAddr").toString();
        account.registerRefresh =
            settings.value("registerRefresh", 300).toInt();
        account.keepAlive = settings.value("keepAlive", 15).toInt();
        account.publish = settings.value("publish", false).toBool();
        account.ice = settings.value("ice", false).toBool();
        account.allowRewrite =
            settings.value("allowRewrite", false).toBool();
        account.disableSessionTimer =
            settings.value("disableSessionTimer", false).toBool();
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
        settings.setValue("authID", account.authID);
        settings.setValue("password", account.password);
        settings.setValue("digest", account.digest);
        settings.setValue("rememberPassword", account.rememberPassword);
        settings.setValue("domain", account.domain);
        settings.setValue("port", account.port);
        settings.setValue("displayName", account.displayName);
        settings.setValue("dialingPrefix", account.dialingPrefix);
        settings.setValue("dialPlan", account.dialPlan);
        settings.setValue("hideCID", account.hideCID);
        settings.setValue("voicemailNumber", account.voicemailNumber);
        settings.setValue("srtp", account.srtp);
        settings.setValue("transport", account.transport);
        settings.setValue("publicAddr", account.publicAddr);
        settings.setValue("registerRefresh", account.registerRefresh);
        settings.setValue("keepAlive", account.keepAlive);
        settings.setValue("publish", account.publish);
        settings.setValue("ice", account.ice);
        settings.setValue("allowRewrite", account.allowRewrite);
        settings.setValue("disableSessionTimer",
            account.disableSessionTimer);
    }
    settings.endArray();
    settings.sync();
}
