#pragma once

#include <QString>

// Runtime-loaded libobs engine (Windows, obs.dll next to the executable or
// on the DLL search path). No link-time dependency on libobs.
//
// Honesty rules:
//  - Missing DLL / missing symbols  -> State::Unavailable with a reason.
//  - Loaded means only that obs.dll and the well-known entry points were
//    found and (when available) the version string was read. It does NOT
//    mean video/audio/output pipelines work.
//  - startRtmp()/startRecording() return false with a reason unless the
//    engine has actually started AND output creation has been verified.
//    Output creation is NOT verified in this build, so they always fail
//    honestly instead of faking a LIVE state.
//
// ABI note (unverified): obs_startup(const char* locale,
// const char* module_config_path, profiler_name_store_t*) is the standard
// libobs signature; profiler_name_store_t is treated as an opaque pointer
// and nullptr is passed. obs_reset_video/obs_reset_audio take pointers to
// obs_video_info/obs_audio_info structs whose layout we do NOT guess here,
// so they are resolved and reported but never called with fabricated
// structs. Actual startup is gated behind tryStartup(), which only calls
// obs_startup/obs_shutdown with opaque-safe arguments.
class ObsEngine {
public:
    enum class State { Unavailable, Loaded, Started, Failed };

    ObsEngine() = default;
    ~ObsEngine();
    ObsEngine(const ObsEngine&) = delete;
    ObsEngine& operator=(const ObsEngine&) = delete;

    // Probe for obs.dll and resolve symbols. Safe to call repeatedly.
    State probe();
    // Attempt obs_startup with opaque-safe arguments. Only from Loaded.
    bool tryStartup(QString& reason);
    void shutdown();

    State state() const { return m_state; }
    QString reason() const { return m_reason; }
    QString versionString() const { return m_version; }
    bool isStarted() const { return m_state == State::Started; }

    // Never fake success: both return false with a human-readable reason
    // until output creation is implemented and verified against real libobs.
    bool startRtmp(const QString& url, const QString& streamKey, QString& reason);
    bool startRecording(const QString& path, QString& reason);
    void stopOutputs();

private:
    State m_state = State::Unavailable;
    QString m_reason = QStringLiteral("Engine not probed yet.");
    QString m_version;
    void* m_module = nullptr; // HMODULE on Windows, opaque here.
    // Resolved function pointers (opaque; cast at call site on Windows).
    void* m_fnStartup = nullptr;
    void* m_fnShutdown = nullptr;
    void* m_fnResetVideo = nullptr;
    void* m_fnResetAudio = nullptr;
    void* m_fnGetVersionString = nullptr;
    bool m_started = false;
};
