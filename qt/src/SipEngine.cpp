#include "SipEngine.h"

#include <QMetaObject>
#include <QtGlobal>

#include <pjsua-lib/pjsua.h>

#include <cstdlib>
#include <string>

SipEngine* SipEngine::s_instance = nullptr;

namespace {
QString pjString(const pj_str_t& value) {
    return QString::fromUtf8(value.ptr, static_cast<qsizetype>(value.slen));
}

pj_str_t pjString(const std::string& value, pj_str_t& storage) {
    storage = pj_str(const_cast<char*>(value.c_str()));
    return storage;
}

QString callerIdName(const SipAccount& account) {
    if (!account.displayName.isEmpty()) {
        return account.displayName;
    }
    QString domain = account.domain.isEmpty()
        ? account.server
        : account.domain;
    QString label = domain.section('.', 0, 0).trimmed();
    if (label.endsWith("acoustics", Qt::CaseInsensitive)
        && label.size() > 9) {
        label = label.left(label.size() - 9) + " Acoustics";
    }
    label.replace('-', ' ');
    label.replace('_', ' ');
    if (!label.isEmpty()) {
        label[0] = label[0].toUpper();
    }
    return label;
}
}

SipEngine::SipEngine(QObject* parent)
    : QObject(parent) {
    s_instance = this;
}

SipEngine::~SipEngine() {
    stop();
    if (s_instance == this) {
        s_instance = nullptr;
    }
}

bool SipEngine::start() {
    QMutexLocker locker(&m_mutex);
    if (m_started) {
        return true;
    }

    pj_status_t status = pjsua_create();
    if (status != PJ_SUCCESS) {
        emit errorOccurred("Unable to initialize PJSIP.");
        return false;
    }

    pjsua_config uaConfig;
    pjsua_media_config mediaConfig;
    pjsua_config_default(&uaConfig);
    pjsua_media_config_default(&mediaConfig);
    uaConfig.cb.on_reg_state2 = &SipEngine::onRegistrationState;
    uaConfig.cb.on_call_state = &SipEngine::onCallState;
    uaConfig.cb.on_incoming_call = &SipEngine::onIncomingCall;
    static char userAgent[] = "MicroSIP Universal/0.1";
    uaConfig.user_agent = pj_str(userAgent);

    status = pjsua_init(&uaConfig, nullptr, &mediaConfig);
    if (status != PJ_SUCCESS) {
        pjsua_destroy();
        emit errorOccurred("Unable to initialize PJSIP audio and SIP.");
        return false;
    }

    pjsua_transport_config transportConfig;
    pjsua_transport_config_default(&transportConfig);
    status = pjsua_transport_create(PJSIP_TRANSPORT_UDP, &transportConfig,
        &m_udpTransportId);
    if (status != PJ_SUCCESS) {
        pjsua_destroy();
        emit errorOccurred("Unable to create the UDP SIP transport.");
        return false;
    }
    pjsua_transport_create(PJSIP_TRANSPORT_TCP, &transportConfig,
        &m_tcpTransportId);
    pjsua_transport_create(PJSIP_TRANSPORT_TLS, &transportConfig,
        &m_tlsTransportId);

    status = pjsua_start();
    if (status != PJ_SUCCESS) {
        pjsua_destroy();
        emit errorOccurred("Unable to start PJSIP.");
        return false;
    }

    if (qEnvironmentVariableIsSet("MICROSIP_TEST_NULL_AUDIO")) {
        pjsua_set_null_snd_dev();
    }

    m_started = true;
    return true;
}

void SipEngine::stop() {
    QMutexLocker locker(&m_mutex);
    if (!m_started) {
        return;
    }
    pjsua_call_hangup_all();
    pjsua_destroy();
    m_started = false;
    m_callId = PJSUA_INVALID_ID;
    m_udpTransportId = PJSUA_INVALID_ID;
    m_tcpTransportId = PJSUA_INVALID_ID;
    m_tlsTransportId = PJSUA_INVALID_ID;
    m_accounts.clear();
}

int SipEngine::registerAccount(const SipAccount& account) {
    QMutexLocker locker(&m_mutex);
    if (!m_started) {
        emit errorOccurred("PJSIP is not running.");
        return PJSUA_INVALID_ID;
    }

    pjsua_acc_config config;
    pjsua_acc_config_default(&config);
    config.reg_timeout = account.registerRefresh > 0
        ? account.registerRefresh
        : 300;
    config.ka_interval = account.keepAlive;
    config.register_on_acc_add = PJ_TRUE;
    config.publish_enabled = account.publish ? PJ_TRUE : PJ_FALSE;
    config.ice_cfg_use = PJSUA_ICE_CONFIG_USE_CUSTOM;
    config.ice_cfg.enable_ice = account.ice ? PJ_TRUE : PJ_FALSE;
    config.allow_via_rewrite =
        account.allowRewrite ? PJ_TRUE : PJ_FALSE;
    config.allow_sdp_nat_rewrite = config.allow_via_rewrite;
    config.allow_contact_rewrite =
        account.allowRewrite ? 2 : PJ_FALSE;
    config.contact_rewrite_method =
        PJSUA_CONTACT_REWRITE_ALWAYS_UPDATE
        | PJSUA_CONTACT_REWRITE_UNREGISTER;
    config.use_timer = account.disableSessionTimer
        ? PJSUA_SIP_TIMER_INACTIVE
        : PJSUA_SIP_TIMER_OPTIONAL;

    if (account.srtp == "optional") {
        config.use_srtp = PJMEDIA_SRTP_OPTIONAL;
    }
    else if (account.srtp == "mandatory") {
        config.use_srtp = PJMEDIA_SRTP_MANDATORY;
    }
    else if (account.srtp == "dtls-sdes") {
        config.use_srtp = PJMEDIA_SRTP_MANDATORY;
        config.enable_rtcp_mux = PJ_TRUE;
        config.srtp_opt.keying_count = 2;
        config.srtp_opt.keying[0] = PJMEDIA_SRTP_KEYING_DTLS_SRTP;
        config.srtp_opt.keying[1] = PJMEDIA_SRTP_KEYING_SDES;
    }
    else if (account.srtp == "dtls") {
        config.use_srtp = PJMEDIA_SRTP_MANDATORY;
        config.enable_rtcp_mux = PJ_TRUE;
        config.srtp_opt.keying_count = 1;
        config.srtp_opt.keying[0] = PJMEDIA_SRTP_KEYING_DTLS_SRTP;
    }
    else {
        config.use_srtp = PJMEDIA_SRTP_DISABLED;
    }

    if (account.transport == "tcp"
        && m_tcpTransportId != PJSUA_INVALID_ID) {
        config.transport_id = m_tcpTransportId;
    }
    else if (account.transport == "tls"
        && m_tlsTransportId != PJSUA_INVALID_ID) {
        config.transport_id = m_tlsTransportId;
    }
    else if (account.transport == "udp"
        && m_udpTransportId != PJSUA_INVALID_ID) {
        config.transport_id = m_udpTransportId;
    }

    const QString domain = account.domain.isEmpty()
        ? account.server
        : account.domain;
    std::string id;
    const QString displayName = callerIdName(account);
    if (!displayName.isEmpty()) {
        id = "\"" + displayName.toStdString() + "\" <sip:";
    }
    else {
        id = "sip:";
    }
    id += account.username.toStdString() + "@" + domain.toStdString();
    if (!displayName.isEmpty()) {
        id += ">";
    }

    QString server = account.server;
    if (!server.startsWith("sip:", Qt::CaseInsensitive)) {
        server = "sip:" + server;
    }
    std::string regUri = server.toStdString();
    std::string username = account.authID.isEmpty()
        ? account.username.toStdString()
        : account.authID.toStdString();
    std::string password = account.password.toStdString();
    std::string digest = account.digest.toStdString();
    std::string proxy = account.proxy.toStdString();
    std::string publicAddr = account.publicAddr.toStdString();

    pj_str_t idStorage;
    pj_str_t regUriStorage;
    pj_str_t usernameStorage;
    pj_str_t passwordStorage;
    pj_str_t digestStorage;
    pj_str_t proxyStorage;
    pj_str_t publicAddrStorage;

    config.id = pjString(id, idStorage);
    config.reg_uri = pjString(regUri, regUriStorage);
    config.cred_count = 1;
    static char realm[] = "*";
    static char scheme[] = "Digest";
    config.cred_info[0].realm = pj_str(realm);
    config.cred_info[0].scheme = pj_str(scheme);
    config.cred_info[0].username = pjString(username, usernameStorage);
    if (!digest.empty()) {
        config.cred_info[0].data_type = PJSIP_CRED_DATA_DIGEST;
        config.cred_info[0].data = pjString(digest, digestStorage);
    }
    else {
        config.cred_info[0].data_type = PJSIP_CRED_DATA_PLAIN_PASSWD;
        config.cred_info[0].data = pjString(password, passwordStorage);
    }

    if (!proxy.empty()) {
        QString proxyText = account.proxy;
        if (account.port > 0 && !proxyText.contains(':')) {
            proxyText += ":" + QString::number(account.port);
        }
        config.proxy_cnt = 1;
        config.proxy[0] = pjString(
            "sip:" + proxyText.toStdString(), proxyStorage);
    }

    if (!publicAddr.empty()) {
        config.rtp_cfg.public_addr =
            pjString(publicAddr, publicAddrStorage);
    }

    pjsua_acc_id accountId = PJSUA_INVALID_ID;
    pj_status_t status = pjsua_acc_add(&config, PJ_TRUE, &accountId);
    if (status != PJ_SUCCESS) {
        emit errorOccurred("Unable to register the SIP account.");
        return PJSUA_INVALID_ID;
    }

    m_accounts.insert(accountId, account);
    return accountId;
}

void SipEngine::unregisterAccount(int accountId) {
    QMutexLocker locker(&m_mutex);
    if (accountId != PJSUA_INVALID_ID && pjsua_acc_is_valid(accountId)) {
        pjsua_acc_del(accountId);
    }
    m_accounts.remove(accountId);
}

bool SipEngine::makeCall(int accountId, const QString& number) {
    QMutexLocker locker(&m_mutex);
    if (!m_started || !pjsua_acc_is_valid(accountId)) {
        emit errorOccurred("Select a valid registered account.");
        return false;
    }

    QString target = number;
    if (!target.contains('@')) {
        target.remove('-');
        target.remove('(');
        target.remove(')');
        target.remove('/');
        target.remove(' ');
        const SipAccount account = m_accounts.value(accountId);
        if (target.length() > 3
            && !account.dialingPrefix.isEmpty()) {
            if (target.startsWith('+')) {
                target.remove(0, 1);
            }
            target = account.dialingPrefix + target;
        }
        QString domain = account.domain;
        if (domain.isEmpty()) {
            domain = account.server;
        }
        target = "sip:" + target + "@" + domain;
    }
    else if (!target.startsWith("sip:", Qt::CaseInsensitive)) {
        target = "sip:" + target;
    }

    std::string targetUtf8 = target.toStdString();
    pj_str_t targetStorage;
    pj_str_t targetUri = pjString(targetUtf8, targetStorage);
    pjsua_msg_data msgData;
    pjsua_msg_data_init(&msgData);
    pjsip_generic_string_hdr preferredIdentity;
    pjsip_generic_string_hdr assertedIdentity;
    pjsip_generic_string_hdr remotePartyHeader;
    static char preferredNameValue[] = "P-Preferred-Identity";
    static char assertedNameValue[] = "P-Asserted-Identity";
    static char remotePartyNameValue[] = "Remote-Party-ID";
    pj_str_t preferredName = pj_str(preferredNameValue);
    pj_str_t assertedName = pj_str(assertedNameValue);
    pj_str_t remotePartyName = pj_str(remotePartyNameValue);
    const SipAccount account = m_accounts.value(accountId);
    const QString domain = account.domain.isEmpty()
        ? account.server
        : account.domain;
    const QString callerId = "\"" + callerIdName(account)
        + "\" <sip:" + account.username + "@" + domain + ">";
    std::string callerIdUtf8 = callerId.toStdString();
    pj_str_t callerIdStorage;
    pj_str_t callerIdValue = pjString(callerIdUtf8, callerIdStorage);
    const QString remotePartyIdText = callerId
        + ";screen=yes;party=calling";
    std::string remotePartyIdUtf8 = remotePartyIdText.toStdString();
    pj_str_t remotePartyIdStorage;
    pj_str_t remotePartyIdValue =
        pjString(remotePartyIdUtf8, remotePartyIdStorage);
    pjsip_generic_string_hdr_init2(
        &preferredIdentity, &preferredName, &callerIdValue);
    pjsip_generic_string_hdr_init2(
        &assertedIdentity, &assertedName, &callerIdValue);
    pjsip_generic_string_hdr_init2(
        &remotePartyHeader, &remotePartyName, &remotePartyIdValue);
    pj_list_push_back(&msgData.hdr_list, &preferredIdentity);
    pj_list_push_back(&msgData.hdr_list, &assertedIdentity);
    pj_list_push_back(&msgData.hdr_list, &remotePartyHeader);

    pjsua_call_id callId = PJSUA_INVALID_ID;
    pj_status_t status = pjsua_call_make_call(accountId, &targetUri, 0,
        &msgData, nullptr, &callId);
    if (status != PJ_SUCCESS) {
        emit errorOccurred("Unable to place the call.");
        return false;
    }

    m_callId = callId;
    return true;
}

bool SipEngine::sendDtmf(const QString& digits) {
    QMutexLocker locker(&m_mutex);
    if (!m_started || m_callId == PJSUA_INVALID_ID) {
        return false;
    }

    std::string digitsUtf8 = digits.toStdString();
    pj_str_t digitsStorage;
    pj_str_t pjDigits = pjString(digitsUtf8, digitsStorage);
    return pjsua_call_dial_dtmf(m_callId, &pjDigits) == PJ_SUCCESS;
}

QVector<QPair<int, QString>> SipEngine::captureDevices() const {
    QVector<QPair<int, QString>> result;
    pjmedia_aud_dev_info devices[64];
    unsigned count = 64;
    if (pjsua_enum_aud_devs(devices, &count) != PJ_SUCCESS) {
        return result;
    }
    for (unsigned i = 0; i < count; ++i) {
        if (devices[i].input_count > 0) {
            result.append({static_cast<int>(devices[i].id),
                QString::fromUtf8(devices[i].name)});
        }
    }
    return result;
}

QVector<QPair<int, QString>> SipEngine::playbackDevices() const {
    QVector<QPair<int, QString>> result;
    pjmedia_aud_dev_info devices[64];
    unsigned count = 64;
    if (pjsua_enum_aud_devs(devices, &count) != PJ_SUCCESS) {
        return result;
    }
    for (unsigned i = 0; i < count; ++i) {
        if (devices[i].output_count > 0) {
            result.append({static_cast<int>(devices[i].id),
                QString::fromUtf8(devices[i].name)});
        }
    }
    return result;
}

bool SipEngine::setAudioDevices(int captureDevice, int playbackDevice) {
    QMutexLocker locker(&m_mutex);
    return m_started
        && pjsua_set_snd_dev(captureDevice, playbackDevice) == PJ_SUCCESS;
}

bool SipEngine::setInputVolume(int volume) {
    QMutexLocker locker(&m_mutex);
    if (!m_started) {
        return false;
    }
    const float level = qBound(0, volume, 100) / 100.0f;
    return pjsua_conf_adjust_rx_level(0, level) == PJ_SUCCESS;
}

bool SipEngine::setOutputVolume(int volume) {
    QMutexLocker locker(&m_mutex);
    if (!m_started) {
        return false;
    }
    const float level = qBound(0, volume, 100) / 100.0f;
    pjsua_call_id calls[PJSUA_MAX_CALLS];
    unsigned count = PJSUA_MAX_CALLS;
    if (pjsua_enum_calls(calls, &count) != PJ_SUCCESS) {
        return false;
    }
    for (unsigned i = 0; i < count; ++i) {
        const pjsua_conf_port_id port =
            pjsua_call_get_conf_port(calls[i]);
        if (port != PJSUA_INVALID_ID) {
            pjsua_conf_adjust_rx_level(port, level);
        }
    }
    return true;
}

void SipEngine::answerCall() {
    QMutexLocker locker(&m_mutex);
    if (m_callId != PJSUA_INVALID_ID) {
        pjsua_call_answer(m_callId, 200, nullptr, nullptr);
    }
}

void SipEngine::hangupCall() {
    QMutexLocker locker(&m_mutex);
    if (m_callId != PJSUA_INVALID_ID) {
        pjsua_call_hangup(m_callId, 0, nullptr, nullptr);
    }
}

void SipEngine::onRegistrationState(pjsua_acc_id accountId,
    pjsua_reg_info* info) {
    if (s_instance) {
        s_instance->handleRegistrationState(accountId, info);
    }
}

void SipEngine::onCallState(pjsua_call_id callId, pjsip_event* event) {
    if (s_instance) {
        s_instance->handleCallState(callId, event);
    }
}

void SipEngine::onIncomingCall(pjsua_acc_id accountId, pjsua_call_id callId,
    pjsip_rx_data* data) {
    if (s_instance) {
        s_instance->handleIncomingCall(accountId, callId, data);
    }
}

void SipEngine::handleRegistrationState(pjsua_acc_id accountId,
    pjsua_reg_info* info) {
    pjsua_acc_info accountInfo;
    if (pjsua_acc_get_info(accountId, &accountInfo) != PJ_SUCCESS) {
        return;
    }
    const bool registered = accountInfo.status == 200;
    const QString reason = pjString(accountInfo.status_text);
    QMetaObject::invokeMethod(this, [this, accountId, registered, reason]() {
        emit registrationChanged(accountId, registered, reason);
    }, Qt::QueuedConnection);
}

void SipEngine::handleCallState(pjsua_call_id callId, pjsip_event* event) {
    Q_UNUSED(event);
    pjsua_call_info callInfo;
    if (pjsua_call_get_info(callId, &callInfo) != PJ_SUCCESS) {
        return;
    }
    const QString state = pjString(callInfo.state_text);
    const QString remote = pjString(callInfo.remote_info);
    if (qEnvironmentVariableIsSet("MICROSIP_TEST_AUTOANSWER")
        && state.compare("DISCONNECTED", Qt::CaseInsensitive) == 0) {
        std::exit(0);
    }
    QMetaObject::invokeMethod(this, [this, callId, state, remote]() {
        {
            QMutexLocker locker(&m_mutex);
            if (callId == m_callId
                && state.compare("DISCONNECTED", Qt::CaseInsensitive) == 0) {
                m_callId = PJSUA_INVALID_ID;
            }
        }
        emit callStateChanged(state, remote);
    }, Qt::QueuedConnection);
}

void SipEngine::handleIncomingCall(pjsua_acc_id accountId,
    pjsua_call_id callId, pjsip_rx_data* data) {
    Q_UNUSED(accountId);
    Q_UNUSED(data);
    pjsua_call_info callInfo;
    if (pjsua_call_get_info(callId, &callInfo) != PJ_SUCCESS) {
        return;
    }
    if (qEnvironmentVariableIsSet("MICROSIP_TEST_AUTOANSWER")) {
        pjsua_call_answer(callId, 200, nullptr, nullptr);
    }
    const QString remote = pjString(callInfo.remote_info);
    QMetaObject::invokeMethod(this, [this, accountId, callId, remote]() {
        {
            QMutexLocker locker(&m_mutex);
            m_callId = callId;
        }
        emit incomingCall(accountId, remote);
    }, Qt::QueuedConnection);
}
