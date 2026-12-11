#pragma once

#include <QString>

// Secure storage for secrets (RTMP stream key, future tokens).
//
// Windows: Windows Credential Manager (WinCred, advapi32), generic
// credentials under target names such as "DZLiveStudio/rtmp-stream-key".
// Other platforms: every operation reports unavailable (returns false);
// secrets are never written to QSettings, files, or logs as a fallback.
//
// Secret values are never logged by this class.
class CredentialStore {
public:
    // Well-known target names.
    static QString rtmpStreamKeyTarget() { return QStringLiteral("DZLiveStudio/rtmp-stream-key"); }

    static bool isAvailable();

    // Store (create or replace) a secret. Returns false when unavailable.
    static bool store(const QString& target, const QString& secret);
    // Read a secret into `out`. Returns false when unavailable or absent.
    static bool read(const QString& target, QString& out);
    // Delete a secret. Returns true when it is gone afterwards.
    static bool remove(const QString& target);
    static bool exists(const QString& target);
};
