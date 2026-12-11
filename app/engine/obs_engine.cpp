#include "engine/obs_engine.hpp"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace {
// Standard libobs C API signatures (well-known, stable across libobs 28-31).
// profiler_name_store_t / obs_video_info / obs_audio_info are opaque here.
using ObsStartupFn = bool (*)(const char* locale, const char* moduleConfigPath, void* profilerStore);
using ObsShutdownFn = void (*)();
using ObsGetVersionStringFn = const char* (*)();
} // namespace
#endif

ObsEngine::~ObsEngine() { shutdown(); }

ObsEngine::State ObsEngine::probe() {
    if (m_state == State::Started || m_state == State::Loaded)
        return m_state;
#ifdef _WIN32
    HMODULE module = LoadLibraryW(L"obs.dll");
    if (module == nullptr) {
        m_state = State::Unavailable;
        m_reason = QStringLiteral(
            "libobs (obs.dll) was not found next to DZLiveStudio or on the DLL search path. "
            "Streaming/recording engine is unavailable; no output can start.");
        return m_state;
    }
    m_module = module;
    m_fnStartup = reinterpret_cast<void*>(GetProcAddress(module, "obs_startup"));
    m_fnShutdown = reinterpret_cast<void*>(GetProcAddress(module, "obs_shutdown"));
    m_fnResetVideo = reinterpret_cast<void*>(GetProcAddress(module, "obs_reset_video"));
    m_fnResetAudio = reinterpret_cast<void*>(GetProcAddress(module, "obs_reset_audio"));
    m_fnGetVersionString =
        reinterpret_cast<void*>(GetProcAddress(module, "obs_get_version_string"));

    if (m_fnStartup == nullptr || m_fnShutdown == nullptr) {
        m_state = State::Failed;
        m_reason = QStringLiteral(
            "obs.dll was found but obs_startup/obs_shutdown symbols are missing; "
            "this does not look like a compatible libobs build.");
        return m_state;
    }
    if (m_fnGetVersionString != nullptr) {
        const char* version =
            reinterpret_cast<ObsGetVersionStringFn>(m_fnGetVersionString)();
        if (version != nullptr)
            m_version = QString::fromUtf8(version);
    }
    m_state = State::Loaded;
    m_reason = m_version.isEmpty()
                   ? QStringLiteral("libobs loaded; version string unavailable. "
                                    "Output creation is not verified in this build.")
                   : QStringLiteral("libobs %1 loaded. Output creation is not verified "
                                    "in this build.")
                         .arg(m_version);
    return m_state;
#else
    m_state = State::Unavailable;
    m_reason = QStringLiteral("libobs engine loading is Windows-only in this build.");
    return m_state;
#endif
}

bool ObsEngine::tryStartup(QString& reason) {
    if (m_state == State::Started) {
        reason.clear();
        return true;
    }
    if (probe() != State::Loaded) {
        reason = m_reason;
        return false;
    }
#ifdef _WIN32
    if (m_fnStartup == nullptr) {
        reason = QStringLiteral("obs_startup symbol is missing.");
        m_state = State::Failed;
        m_reason = reason;
        return false;
    }
    // Opaque-safe call: locale + no module config path + no profiler store.
    const bool ok = reinterpret_cast<ObsStartupFn>(m_fnStartup)("en-US", nullptr, nullptr);
    if (!ok) {
        m_state = State::Failed;
        m_reason = QStringLiteral("obs_startup returned false.");
        reason = m_reason;
        return false;
    }
    m_started = true;
    m_state = State::Started;
    m_reason = QStringLiteral(
        "libobs started. Video/audio reset and output creation are not verified "
        "in this build, so streaming/recording still cannot start.");
    reason.clear();
    return true;
#else
    reason = m_reason;
    return false;
#endif
}

void ObsEngine::shutdown() {
#ifdef _WIN32
    if (m_started && m_fnShutdown != nullptr)
        reinterpret_cast<ObsShutdownFn>(m_fnShutdown)();
    m_started = false;
    if (m_module != nullptr) {
        FreeLibrary(static_cast<HMODULE>(m_module));
        m_module = nullptr;
    }
    m_fnStartup = m_fnShutdown = m_fnResetVideo = m_fnResetAudio = m_fnGetVersionString = nullptr;
    if (m_state == State::Started || m_state == State::Loaded) {
        m_state = State::Unavailable;
        m_reason = QStringLiteral("Engine shut down.");
    }
#endif
}

bool ObsEngine::startRtmp(const QString& url, const QString& streamKey, QString& reason) {
    Q_UNUSED(url);
    Q_UNUSED(streamKey); // Never log or echo the key.
    if (!isStarted()) {
        reason = QStringLiteral("Streaming engine is not started. ") + m_reason;
        return false;
    }
    reason = QStringLiteral(
        "RTMP output creation is not implemented/verified against libobs in this "
        "build, so the stream was NOT started. No LIVE state is claimed.");
    return false;
}

bool ObsEngine::startRecording(const QString& path, QString& reason) {
    Q_UNUSED(path);
    if (!isStarted()) {
        reason = QStringLiteral("Recording engine is not started. ") + m_reason;
        return false;
    }
    reason = QStringLiteral(
        "Recording output creation is not implemented/verified against libobs in "
        "this build, so recording was NOT started.");
    return false;
}

void ObsEngine::stopOutputs() {
    // No outputs can be running (see startRtmp/startRecording honesty rule).
}
