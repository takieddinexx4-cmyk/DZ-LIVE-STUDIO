#include "credential_store.hpp"

#include <QByteArray>

#include <string>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <wincred.h>
#include <cstring>
#endif

bool CredentialStore::isAvailable() {
#ifdef _WIN32
    return true;
#else
    return false;
#endif
}

bool CredentialStore::store(const QString& target, const QString& secret) {
#ifdef _WIN32
    if (target.isEmpty() || secret.isEmpty())
        return false;
    const std::wstring targetW = target.toStdWString();
    const QByteArray secretBytes = secret.toUtf8();

    CREDENTIALW cred{};
    cred.Type = CRED_TYPE_GENERIC;
    cred.TargetName = const_cast<LPWSTR>(targetW.c_str());
    cred.CredentialBlobSize = static_cast<DWORD>(secretBytes.size());
    cred.CredentialBlob = reinterpret_cast<LPBYTE>(const_cast<char*>(secretBytes.constData()));
    cred.Persist = CRED_PERSIST_LOCAL_MACHINE;
    cred.UserName = const_cast<LPWSTR>(L"DZLiveStudio");
    return CredWriteW(&cred, 0) != FALSE;
#else
    Q_UNUSED(target);
    Q_UNUSED(secret);
    return false;
#endif
}

bool CredentialStore::read(const QString& target, QString& out) {
    out.clear();
#ifdef _WIN32
    if (target.isEmpty())
        return false;
    const std::wstring targetW = target.toStdWString();
    PCREDENTIALW cred = nullptr;
    if (CredReadW(targetW.c_str(), CRED_TYPE_GENERIC, 0, &cred) == FALSE || cred == nullptr)
        return false;
    bool ok = false;
    if (cred->CredentialBlob != nullptr && cred->CredentialBlobSize > 0) {
        out = QString::fromUtf8(reinterpret_cast<const char*>(cred->CredentialBlob),
                                static_cast<int>(cred->CredentialBlobSize));
        ok = !out.isEmpty();
    }
    // Best-effort scrub of the blob copy before freeing it.
    if (cred->CredentialBlob != nullptr && cred->CredentialBlobSize > 0)
        std::memset(cred->CredentialBlob, 0, cred->CredentialBlobSize);
    CredFree(cred);
    return ok;
#else
    Q_UNUSED(target);
    return false;
#endif
}

bool CredentialStore::remove(const QString& target) {
#ifdef _WIN32
    if (target.isEmpty())
        return false;
    const std::wstring targetW = target.toStdWString();
    if (CredDeleteW(targetW.c_str(), CRED_TYPE_GENERIC, 0) != FALSE)
        return true;
    return GetLastError() == ERROR_NOT_FOUND;
#else
    Q_UNUSED(target);
    return false;
#endif
}

bool CredentialStore::exists(const QString& target) {
    QString tmp;
    const bool found = read(target, tmp);
    tmp.fill(QChar('\0'));
    return found;
}
