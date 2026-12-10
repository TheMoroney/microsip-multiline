#pragma once

#include "Account.h"

#include <QVector>

class AccountStore {
public:
    static QVector<SipAccount> load();
    static void save(const QVector<SipAccount>& accounts);
};
