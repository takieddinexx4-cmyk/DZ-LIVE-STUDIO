// DZ LIVE STUDIO entry point.
//
// --self-test and --version are handled BEFORE creating QGuiApplication so
// they work headless in CI. The Windows build is a GUI-subsystem executable
// (WIN32_EXECUTABLE), so on Windows we attach to the parent console first
// to make stdout visible.

#include "app_controller.hpp"

#include "dz/i18n.hpp"
#include "dz/json.hpp"
#include "dz/output_paths.hpp"
#include "dz/redaction.hpp"
#include "dz/settings.hpp"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QString>
#include <QUrl>

#include <cstdio>
#include <cstring>
#include <string>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

#ifndef DZ_VERSION_STRING
#define DZ_VERSION_STRING "1.0.0"
#endif

namespace {

void attachParentConsole() {
#ifdef _WIN32
    if (AttachConsole(ATTACH_PARENT_PROCESS) != FALSE) {
        FILE* stream = nullptr;
        freopen_s(&stream, "CONOUT$", "w", stdout);
        freopen_s(&stream, "CONOUT$", "w", stderr);
    }
#endif
}

bool check(bool condition, const char* name) {
    std::printf("[self-test] %s: %s\n", name, condition ? "ok" : "FAIL");
    return condition;
}

int runSelfTest() {
    bool ok = true;

    // Settings: defaults validate cleanly and survive a JSON round-trip.
    const dz::core::AppSettings settings;
    ok &= check(settings.validate().empty(), "settings validate (defaults)");
    const std::string settingsJson = dz::core::toJson(settings).stringify();
    const auto parsedSettings = dz::core::JsonValue::parse(settingsJson);
    ok &= check(parsedSettings.has_value(), "settings JSON parses");
    if (parsedSettings.has_value()) {
        const dz::core::AppSettings restored =
            dz::core::settingsFromJson(*parsedSettings);
        ok &= check(restored.language == settings.language &&
                        restored.canvasWidth == settings.canvasWidth &&
                        restored.fps == settings.fps,
                    "settings JSON round-trip");
    }

    // Output paths: default inputs must not claim any path is ready to go
    // live (no approvals, no RTMP, no engine) and must not recommend one
    // that is unavailable.
    const auto assessments = dz::core::assessPaths(dz::core::OutputInputs{});
    ok &= check(assessments.size() == 4, "assessPaths returns A/B/C/D");
    const auto recommended = dz::core::recommendPath(assessments);
    bool recommendationHonest = true;
    if (recommended.has_value()) {
        recommendationHonest = false;
        for (const auto& a : assessments) {
            if (a.path == *recommended && a.state == dz::core::PathState::Available)
                recommendationHonest = true;
        }
    }
    ok &= check(recommendationHonest, "recommendPath only recommends Available");

    // Redaction: a dummy key must be masked, never echoed.
    const std::string dummy = "stream_key=DUMMYSECRETVALUE1234567890";
    const std::string redacted = dz::core::redactSecrets(dummy);
    ok &= check(redacted.find("DUMMYSECRETVALUE") == std::string::npos,
                "redaction masks dummy key");

    // JSON round-trip.
    const auto parsed = dz::core::JsonValue::parse("{\"a\":1,\"b\":\"x\",\"c\":[true,null]}");
    ok &= check(parsed.has_value() && parsed->isObject(), "JSON parse");
    if (parsed.has_value()) {
        const auto reparsed = dz::core::JsonValue::parse(parsed->stringify());
        ok &= check(reparsed.has_value() && *reparsed == *parsed, "JSON round-trip");
    }

    // i18n: Arabic is RTL and the default; known keys localize.
    ok &= check(dz::core::isRtl(dz::core::Language::Arabic), "i18n Arabic RTL");
    ok &= check(!dz::core::isRtl(dz::core::Language::English), "i18n English LTR");
    ok &= check(dz::core::parseLanguage("fr") == dz::core::Language::French,
                "i18n parseLanguage fr");
    ok &= check(dz::core::tr(dz::core::Language::English, "dashboard") == "Dashboard",
                "i18n tr dashboard");

    std::printf(ok ? "PASS\n" : "FAIL\n");
    return ok ? 0 : 1;
}

} // namespace

int main(int argc, char* argv[]) {
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--self-test") == 0) {
            attachParentConsole();
            return runSelfTest();
        }
        if (std::strcmp(argv[i], "--version") == 0) {
            attachParentConsole();
            std::printf("DZ LIVE STUDIO %s\n", DZ_VERSION_STRING);
            return 0;
        }
    }

    QGuiApplication app(argc, argv);
    QGuiApplication::setOrganizationName(QStringLiteral("DZLiveStudio"));
    QGuiApplication::setOrganizationDomain(QStringLiteral("dzlivestudio.local"));
    QGuiApplication::setApplicationName(QStringLiteral("DZLiveStudio"));
    QGuiApplication::setApplicationVersion(QStringLiteral(DZ_VERSION_STRING));

    AppController controller;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("app"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/qml/Main.qml")));
    if (engine.rootObjects().isEmpty()) {
        std::fprintf(stderr,
                     "DZ LIVE STUDIO: failed to load qrc:/qml/Main.qml. "
                     "Check that ui/resources.qrc was compiled into the executable.\n");
        return 1;
    }
    return QGuiApplication::exec();
}
