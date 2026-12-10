#include "MainWindow.h"
#include "SipEngine.h"
#include "AccountStore.h"

#include <QApplication>
#include <QCoreApplication>
#include <QTimer>
#include <QVector>

#include <cstdlib>

int main(int argc, char* argv[]) {
    QStringList arguments;
    arguments.reserve(argc);
    for (int i = 0; i < argc; ++i) {
        arguments.append(QString::fromLocal8Bit(argv[i]));
    }
    const int testIndex = arguments.indexOf("--loopback-test");
    if (testIndex >= 0) {
        if (testIndex + 2 >= arguments.size()) {
            return 2;
        }

        QCoreApplication app(argc, argv);
        SipEngine engine;
        const QString endpoint = arguments[testIndex + 1];
        const QString username = arguments[testIndex + 2];
        SipAccount account;
        account.label = username;
        account.server = endpoint;
        account.domain = endpoint;
        account.username = username;
        account.password = "test-password";

        bool callSeen = false;
        bool registrationSeen = false;
        QObject::connect(&engine, &SipEngine::registrationChanged,
            [&engine, &callSeen, &registrationSeen, endpoint]
            (int accountId, bool registered, const QString&) {
                if (!registered || registrationSeen) {
                    return;
                }
                registrationSeen = true;
                callSeen = engine.makeCall(accountId,
                    "sip:600@" + endpoint);
                if (!callSeen) {
                    QCoreApplication::exit(3);
                }
            });
        QObject::connect(&engine, &SipEngine::callStateChanged,
            [&engine, &callSeen](const QString& state, const QString&) {
                if (callSeen
                    && state.compare("DISCONNECTED", Qt::CaseInsensitive) == 0) {
                    std::exit(0);
                }
            });
        QObject::connect(&engine, &SipEngine::errorOccurred,
            [](const QString&) {
                QCoreApplication::exit(4);
            });

        QTimer timeout;
        timeout.setSingleShot(true);
        QObject::connect(&timeout, &QTimer::timeout, []() {
            QCoreApplication::exit(5);
        });
        timeout.start(30000);

        if (!engine.start()) {
            return 6;
        }
        const int accountId = engine.registerAccount(account);
        if (accountId == PJSUA_INVALID_ID) {
            return 7;
        }
        return app.exec();
    }

    const int liveCallTestIndex = arguments.indexOf("--live-call-test");
    if (liveCallTestIndex >= 0) {
        if (liveCallTestIndex + 1 >= arguments.size()) {
            return 2;
        }

        QCoreApplication app(argc, argv);
        SipEngine engine;
        const QVector<SipAccount> accounts = AccountStore::load();
        if (accounts.isEmpty()) {
            return 7;
        }
        const SipAccount account = accounts.first();
        const QString target = arguments[liveCallTestIndex + 1];

        bool callSeen = false;
        QObject::connect(&engine, &SipEngine::registrationChanged,
            [&engine, &callSeen, target]
            (int accountId, bool registered, const QString&) {
                if (!registered || callSeen) {
                    return;
                }
                callSeen = true;
                if (!engine.makeCall(accountId, target)) {
                    QCoreApplication::exit(3);
                }
            });
        QObject::connect(&engine, &SipEngine::callStateChanged,
            [&callSeen](const QString& state, const QString&) {
                if (callSeen
                    && state.compare("DISCONNECTED", Qt::CaseInsensitive) == 0) {
                    std::exit(0);
                }
            });
        QObject::connect(&engine, &SipEngine::errorOccurred,
            [](const QString&) {
                QCoreApplication::exit(4);
            });

        QTimer timeout;
        timeout.setSingleShot(true);
        QObject::connect(&timeout, &QTimer::timeout, []() {
            QCoreApplication::exit(5);
        });
        timeout.start(30000);

        if (!engine.start()) {
            return 6;
        }
        if (engine.registerAccount(account) == PJSUA_INVALID_ID) {
            return 7;
        }
        return app.exec();
    }

    const int incomingTestIndex = arguments.indexOf("--loopback-incoming-test");
    if (incomingTestIndex >= 0) {
        if (incomingTestIndex + 2 >= arguments.size()) {
            return 2;
        }

        QCoreApplication app(argc, argv);
        SipEngine engine;
        const QString endpoint = arguments[incomingTestIndex + 1];
        const QString username = arguments[incomingTestIndex + 2];
        SipAccount account;
        account.label = username;
        account.server = endpoint;
        account.domain = endpoint;
        account.username = username;
        account.password = "test-password";

        QObject::connect(&engine, &SipEngine::incomingCall,
            [&engine](int, const QString&) {
                engine.answerCall();
            });
        QObject::connect(&engine, &SipEngine::callStateChanged,
            [](const QString& state, const QString&) {
                if (state.compare("DISCONNECTED", Qt::CaseInsensitive) == 0) {
                    std::exit(0);
                }
            });
        QObject::connect(&engine, &SipEngine::errorOccurred,
            [](const QString&) {
                QCoreApplication::exit(4);
            });

        QTimer timeout;
        timeout.setSingleShot(true);
        QObject::connect(&timeout, &QTimer::timeout, []() {
            QCoreApplication::exit(5);
        });
        timeout.start(30000);

        if (!engine.start()) {
            return 6;
        }
        if (engine.registerAccount(account) == PJSUA_INVALID_ID) {
            return 7;
        }
        return app.exec();
    }

    const int multilineTestIndex = arguments.indexOf("--loopback-multiline-test");
    if (multilineTestIndex >= 0) {
        if (multilineTestIndex + 4 >= arguments.size()) {
            return 2;
        }

        QCoreApplication app(argc, argv);
        SipEngine engine;
        const QString endpoint = arguments[multilineTestIndex + 1];
        const QString usernameOne = arguments[multilineTestIndex + 2];
        const QString usernameTwo = arguments[multilineTestIndex + 3];
        const QString usernameThree = arguments[multilineTestIndex + 4];

        SipAccount accountOne;
        accountOne.label = usernameOne;
        accountOne.server = endpoint;
        accountOne.domain = endpoint;
        accountOne.username = usernameOne;
        accountOne.password = "test-password";

        SipAccount accountTwo;
        accountTwo.label = usernameTwo;
        accountTwo.server = endpoint;
        accountTwo.domain = endpoint;
        accountTwo.username = usernameTwo;
        accountTwo.password = "test-password";

        SipAccount accountThree;
        accountThree.label = usernameThree;
        accountThree.server = endpoint;
        accountThree.domain = endpoint;
        accountThree.username = usernameThree;
        accountThree.password = "test-password";

        QVector<int> accountIds;
        int registrationCount = 0;
        int callCount = 0;
        QObject::connect(&engine, &SipEngine::registrationChanged,
            [&engine, &accountIds, &registrationCount, &callCount, endpoint]
            (int accountId, bool registered, const QString&) {
                if (!registered || !accountIds.contains(accountId)) {
                    return;
                }
                ++registrationCount;
                if (registrationCount == 3 && callCount == 0) {
                    callCount = 1;
                    if (!engine.makeCall(accountIds[0],
                        "sip:600@" + endpoint)) {
                        QCoreApplication::exit(3);
                    }
                }
            });
        QObject::connect(&engine, &SipEngine::callStateChanged,
            [&engine, &accountIds, &callCount, endpoint]
            (const QString& state, const QString&) {
                if (state.compare("DISCONNECTED", Qt::CaseInsensitive) != 0) {
                    return;
                }
                if (callCount == 1) {
                    callCount = 2;
                    if (!engine.makeCall(accountIds[1],
                        "sip:601@" + endpoint)) {
                        QCoreApplication::exit(3);
                    }
                }
                else if (callCount == 2) {
                    callCount = 3;
                    if (!engine.makeCall(accountIds[2],
                        "sip:602@" + endpoint)) {
                        QCoreApplication::exit(3);
                    }
                }
                else if (callCount == 3) {
                    std::exit(0);
                }
            });
        QObject::connect(&engine, &SipEngine::errorOccurred,
            [](const QString&) {
                QCoreApplication::exit(4);
            });

        QTimer timeout;
        timeout.setSingleShot(true);
        QObject::connect(&timeout, &QTimer::timeout, []() {
            QCoreApplication::exit(5);
        });
        timeout.start(30000);

        if (!engine.start()) {
            return 6;
        }
        const int accountIdOne = engine.registerAccount(accountOne);
        const int accountIdTwo = engine.registerAccount(accountTwo);
        const int accountIdThree = engine.registerAccount(accountThree);
        if (accountIdOne == PJSUA_INVALID_ID
            || accountIdTwo == PJSUA_INVALID_ID
            || accountIdThree == PJSUA_INVALID_ID) {
            return 7;
        }
        accountIds.append(accountIdOne);
        accountIds.append(accountIdTwo);
        accountIds.append(accountIdThree);
        return app.exec();
    }

    QApplication app(argc, argv);
    QApplication::setOrganizationName("MicroSIP");
    QApplication::setApplicationName("MicroSIP Universal");

    MainWindow window;
    window.show();
    return app.exec();
}
