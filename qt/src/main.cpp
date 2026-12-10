#include "MainWindow.h"
#include "SipEngine.h"

#include <QApplication>
#include <QCoreApplication>
#include <QTimer>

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

    QApplication app(argc, argv);
    QApplication::setOrganizationName("MicroSIP");
    QApplication::setApplicationName("MicroSIP Universal");

    MainWindow window;
    window.show();
    return app.exec();
}
