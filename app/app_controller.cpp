#include "app_controller.hpp"

#include "credential_store.hpp"

#include "dz/capability.hpp"
#include "dz/events.hpp"
#include "dz/i18n.hpp"
#include "dz/json.hpp"
#include "dz/overlay.hpp"
#include "dz/preflight.hpp"
#include "dz/redaction.hpp"
#include "dz/rtmp.hpp"

#include <QClipboard>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QSettings>
#include <QStandardPaths>
#include <QUuid>
#include <QVariantMap>

#include <algorithm>
#include <array>

namespace {

QString qs(const std::string& s) { return QString::fromStdString(s); }
std::string ss(const QString& s) { return s.toStdString(); }

// App-level fallback strings for keys the core table does not define yet.
// Core dz::core::tr always wins when it knows the key.
struct FallbackRow {
    const char* key;
    const char* ar;
    const char* en;
    const char* fr;
};
const FallbackRow kFallback[] = {
    {"app_subtitle", "استوديو البث المباشر على TikTok", "TikTok LIVE streaming studio",
     "Studio de diffusion TikTok LIVE"},
    {"needs_action", "يحتاج إلى إجراء", "Needs action", "Action requise"},
    {"recommended", "موصى به", "Recommended", "Recommandé"},
    {"select", "اختيار", "Select", "Choisir"},
    {"selected", "مختار", "Selected", "Sélectionné"},
    {"native_partner_a", "A — إخراج الشريك الأصلي", "A — Native partner output",
     "A — Sortie partenaire native"},
    {"virtual_camera_b", "B — كاميرا افتراضية إلى TikTok LIVE Studio",
     "B — Virtual camera into TikTok LIVE Studio",
     "B — Caméra virtuelle vers TikTok LIVE Studio"},
    {"manual_rtmp_c", "C — RTMP يدوي", "C — Manual RTMP", "C — RTMP manuel"},
    {"local_d", "D — محلي (تسجيل/معاينة)", "D — Local (record/preview)",
     "D — Local (enregistrement/aperçu)"},
    {"preview_unavailable", "المعاينة غير متاحة: محرك libobs غير مشغّل",
     "Preview unavailable: libobs engine is not running",
     "Aperçu indisponible : moteur libobs non démarré"},
    {"cpu", "المعالج", "CPU", "Processeur"},
    {"process_cpu", "معالج التطبيق", "App CPU", "CPU de l'application"},
    {"memory", "الذاكرة", "Memory", "Mémoire"},
    {"performance_mode", "وضع الأداء", "Performance mode", "Mode performance"},
    {"rtmp_url", "رابط RTMP", "RTMP URL", "URL RTMP"},
    {"stream_key", "مفتاح البث", "Stream key", "Clé de diffusion"},
    {"save_key", "حفظ المفتاح", "Save key", "Enregistrer la clé"},
    {"clear_key", "حذف المفتاح", "Clear key", "Supprimer la clé"},
    {"stream_key_saved", "المفتاح محفوظ في مدير بيانات اعتماد Windows",
     "Key stored in Windows Credential Manager",
     "Clé stockée dans le Gestionnaire d'identifiants Windows"},
    {"stream_key_missing", "لا يوجد مفتاح محفوظ", "No key stored", "Aucune clé stockée"},
    {"key_never_shown", "لا يُعرض المفتاح أبدًا ولا يُحفظ في الإعدادات أو السجلات",
     "The key is never shown and never stored in settings or logs",
     "La clé n'est jamais affichée ni stockée dans les paramètres ou journaux"},
    {"credential_store_unavailable", "مدير بيانات الاعتماد غير متاح على هذا النظام",
     "Credential Manager is unavailable on this platform",
     "Gestionnaire d'identifiants indisponible sur cette plateforme"},
    {"chat_empty", "لا توجد رسائل بعد. تظهر الرسائل الحقيقية هنا عند وصولها.",
     "No messages yet. Real chat appears here when it arrives.",
     "Aucun message. Le chat réel apparaîtra ici."},
    {"alerts_empty", "لا توجد تنبيهات في الانتظار", "No pending alerts",
     "Aucune alerte en attente"},
    {"generate_test", "إنشاء حدث تجريبي (TEST)", "Generate TEST event",
     "Générer un événement TEST"},
    {"clear", "مسح", "Clear", "Effacer"},
    {"dismiss", "تجاهل", "Dismiss", "Ignorer"},
    {"copy", "نسخ", "Copy", "Copier"},
    {"copied", "تم النسخ", "Copied", "Copié"},
    {"overlay_server", "خادم التراكبات المحلي", "Local overlay server",
     "Serveur local de superpositions"},
    {"start_server", "تشغيل الخادم", "Start server", "Démarrer le serveur"},
    {"stop_server", "إيقاف الخادم", "Stop server", "Arrêter le serveur"},
    {"copy_url", "نسخ الرابط", "Copy URL", "Copier l'URL"},
    {"server_stopped", "الخادم متوقف", "Server stopped", "Serveur arrêté"},
    {"server_localhost_only", "يعمل على 127.0.0.1 فقط مع رمز جلسة",
     "Binds 127.0.0.1 only, with a per-session token",
     "Écoute sur 127.0.0.1 uniquement, avec jeton de session"},
    {"canvas_width", "عرض اللوحة", "Canvas width", "Largeur du canevas"},
    {"canvas_height", "ارتفاع اللوحة", "Canvas height", "Hauteur du canevas"},
    {"fps_label", "الإطارات في الثانية", "FPS", "IPS"},
    {"video_bitrate", "معدل بت الفيديو (kbps)", "Video bitrate (kbps)",
     "Débit vidéo (kbps)"},
    {"audio_bitrate", "معدل بت الصوت (kbps)", "Audio bitrate (kbps)",
     "Débit audio (kbps)"},
    {"encoder", "المشفّر", "Encoder", "Encodeur"},
    {"auth_broker_url", "رابط وسيط المصادقة", "Auth Broker URL", "URL du courtier d'auth"},
    {"community_provider", "مزود المجتمع (غير رسمي)", "Community provider (unofficial)",
     "Fournisseur communautaire (non officiel)"},
    {"community_warning",
     "تحذير: مزود المجتمع غير رسمي ومعطّل افتراضيًا. تفعيله لا يتصل بأي خادم "
     "في هذا الإصدار، وقد يخالف شروط TikTok إذا استُخدم مع نقطة نهاية غير مصرح بها.",
     "Warning: the community provider is unofficial and off by default. Enabling "
     "it connects nowhere in this build, and using an unauthorized endpoint may "
     "violate TikTok's terms.",
     "Avertissement : fournisseur non officiel, désactivé par défaut. Son activation "
     "ne connecte à rien dans cette version ; un point de terminaison non autorisé "
     "peut violer les conditions de TikTok."},
    {"overlay_enabled", "تفعيل التراكبات", "Enable overlays", "Activer les superpositions"},
    {"recording_path", "مسار التسجيل", "Recording path", "Chemin d'enregistrement"},
    {"recording_format", "صيغة التسجيل", "Recording format", "Format d'enregistrement"},
    {"alert_cooldown", "مهلة التنبيهات (ms)", "Alert cooldown (ms)",
     "Délai entre alertes (ms)"},
    {"glass_opacity", "شفافية الزجاج", "Glass opacity", "Opacité du verre"},
    {"settings_saved", "تم حفظ الإعدادات", "Settings saved", "Paramètres enregistrés"},
    {"settings_invalid", "بعض الإعدادات غير صالحة", "Some settings are invalid",
     "Certains paramètres sont invalides"},
    {"scene_name", "اسم المشهد", "Scene name", "Nom de la scène"},
    {"source_kind", "نوع المصدر", "Source kind", "Type de source"},
    {"visible", "ظاهر", "Visible", "Visible"},
    {"active", "نشط", "Active", "Actif"},
    {"no_sources", "لا توجد مصادر في هذا المشهد بعد", "No sources in this scene yet",
     "Aucune source dans cette scène"},
    {"no_scenes", "لا توجد مشاهد بعد", "No scenes yet", "Aucune scène"},
    {"audio_unavailable",
     "التحكم بالصوت يحتاج إلى محرك libobs مشغّل؛ غير متاح حاليًا.",
     "Audio control needs a running libobs engine; unavailable now.",
     "Le contrôle audio nécessite libobs ; indisponible."},
    {"sources_note",
     "تُحفظ المصادر في المشهد، لكن عرضها يحتاج إلى محرك libobs مشغّل.",
     "Sources are saved in the scene, but rendering them needs a running libobs engine.",
     "Les sources sont enregistrées, mais leur rendu nécessite libobs."},
    {"recordings_empty", "لا توجد تسجيلات بعد", "No recordings yet", "Aucun enregistrement"},
    {"account_not_linked", "الحساب غير مرتبط", "Account not linked", "Compte non lié"},
    {"qr_needs_broker",
     "تسجيل الدخول بـ QR يحتاج إلى إعداد وسيط مصادقة (Auth Broker) وموافقة TikTok. "
     "لا يوجد وسيط مستضاف افتراضيًا.",
     "QR login needs an Auth Broker deployment and TikTok approval. "
     "No broker is hosted by default.",
     "La connexion QR nécessite un Auth Broker et l'approbation de TikTok. "
     "Aucun courtier n'est hébergé par défaut."},
    {"qr_broker_explain",
     "تم ضبط رابط الوسيط، لكن يجب نشر الوسيط فعليًا والحصول على موافقة TikTok "
     "قبل أن يعمل تسجيل الدخول بـ QR.",
     "A broker URL is set, but the broker must actually be deployed and TikTok "
     "approval obtained before QR login can work.",
     "Une URL de courtier est définie, mais le courtier doit être déployé et "
     "approuvé par TikTok avant que la connexion QR fonctionne."},
    {"never_password",
     "لا يطلب DZ LIVE STUDIO كلمة مرور TikTok أبدًا، ولا يستخدم ملفات تعريف الارتباط "
     "أو رموز الجلسة.",
     "DZ LIVE STUDIO never asks for your TikTok password and never uses cookies "
     "or session tokens.",
     "DZ LIVE STUDIO ne demande jamais votre mot de passe TikTok et n'utilise "
     "ni cookies ni jetons de session."},
    {"not_live", "غير مباشر", "Not live", "Hors ligne"},
    {"history", "السجل", "History", "Historique"},
    {"tiktok_login_qr", "تسجيل الدخول بـ QR", "TikTok QR login", "Connexion QR TikTok"},
    {"native_partner_output", "إخراج الشريك الأصلي", "Native partner output",
     "Sortie partenaire native"},
    {"virtual_camera", "الكاميرا الافتراضية", "Virtual camera", "Caméra virtuelle"},
    {"virtual_audio", "الصوت الافتراضي", "Virtual audio", "Audio virtuel"},
    {"manual_rtmp", "RTMP يدوي", "Manual RTMP", "RTMP manuel"},
    {"recording", "التسجيل", "Recording", "Enregistrement"},
    {"official_events", "الأحداث الرسمية", "Official events", "Événements officiels"},
    {"community_events", "أحداث المجتمع", "Community events", "Événements communautaires"},
    {"moderation", "الإشراف", "Moderation", "Modération"},
    {"live_studio_installed", "TikTok LIVE Studio مثبت", "TikTok LIVE Studio installed",
     "TikTok LIVE Studio installé"},
    {"resolution_match", "تطابق الدقة", "Resolution match", "Résolution concordante"},
    {"engine", "المحرك", "Engine", "Moteur"},
    {"widget_recent_follower", "آخر متابع", "Recent follower", "Dernier abonné"},
    {"widget_recent_gift", "آخر هدية", "Recent gift", "Dernier cadeau"},
    {"widget_top_gifters", "أفضل الداعمين", "Top gifters", "Meilleurs donateurs"},
    {"widget_top_likers", "أكثر المعجبين", "Top likers", "Meilleurs soutiens"},
    {"widget_gift_goal", "هدف الهدايا", "Gift goal", "Objectif de cadeaux"},
    {"widget_chat_box", "صندوق الدردشة", "Chat box", "Boîte de discussion"},
    {"widget_countdown", "العد التنازلي", "Countdown", "Compte à rebours"},
    {"widget_social_links", "روابط التواصل", "Social links", "Liens sociaux"},
    {"widget_viewer_count", "عدد المشاهدين", "Viewer count", "Nombre de spectateurs"},
    {"widget_event_feed", "سجل الأحداث", "Event feed", "Flux d'événements"},
};

QString stateText(const AppController& app, const QString& state) {
    if (state == QStringLiteral("needs_action"))
        return app.tr(QStringLiteral("needs_action"));
    return app.tr(state); // available / unavailable / needs_setup / unknown
}

} // namespace

AppController::AppController(QObject* parent) : QObject(parent) {
    loadSettings();
    loadScenes();
    m_alertQueue.setCooldownMs(m_settings.alertCooldownMs);
    m_communityProvider.setOptedIn(m_settings.communityProviderEnabled);

    QSettings qs;
    m_rtmpUrl = qs.value(QStringLiteral("rtmp/url")).toString();
    m_hasStreamKey = CredentialStore::exists(CredentialStore::rtmpStreamKeyTarget());

    m_engine.probe();
    logLine(QStringLiteral("info"),
            QStringLiteral("DZ LIVE STUDIO started. Engine: ") + m_engine.reason());

    refreshCapabilities();
    refreshOutputPaths();
    refreshPreflight();
    refreshPerformance();

    connect(&m_perfTimer, &QTimer::timeout, this, &AppController::refreshPerformance);
    m_perfTimer.start(1000);

    if (m_settings.overlayEnabled)
        startOverlay();
}

AppController::~AppController() {
    persistSettings();
    persistScenes();
    m_overlay.stop();
    m_engine.shutdown();
}

QString AppController::tr(const QString& key) const {
    const dz::core::Language lang = dz::core::parseLanguage(m_settings.language);
    const std::string core = dz::core::tr(lang, ss(key));
    if (core != ss(key))
        return qs(core);
    for (const FallbackRow& row : kFallback) {
        if (key == QLatin1String(row.key)) {
            const char* text = lang == dz::core::Language::Arabic   ? row.ar
                               : lang == dz::core::Language::French ? row.fr
                                                                    : row.en;
            return QString::fromUtf8(text);
        }
    }
    return key;
}

QString AppController::language() const { return qs(m_settings.language); }
bool AppController::rtl() const {
    return dz::core::isRtl(dz::core::parseLanguage(m_settings.language));
}

void AppController::setLanguage(const QString& code) {
    const std::string normalized =
        dz::core::languageCode(dz::core::parseLanguage(ss(code.trimmed().toLower())));
    if (m_settings.language == normalized)
        return;
    m_settings.language = normalized;
    persistSettings();
    emit languageChanged();
    emit settingsChanged();
    refreshCapabilities();
    refreshOutputPaths();
    refreshPreflight();
    emit overlayChanged();
    emit accountChanged();
}

void AppController::setTheme(const QString& theme) {
    const QString t = theme.trimmed().toLower();
    if (t != QStringLiteral("dark") && t != QStringLiteral("light"))
        return;
    if (m_settings.theme == ss(t))
        return;
    m_settings.theme = ss(t);
    persistSettings();
    emit themeChanged();
    emit settingsChanged();
}

void AppController::setPerformanceMode(bool enabled) {
    if (m_settings.performanceMode == enabled)
        return;
    m_settings.performanceMode = enabled;
    persistSettings();
    emit performanceModeChanged();
    emit settingsChanged();
}

void AppController::setGlassOpacity(double value) {
    m_settings.glassOpacity = std::clamp(value, 0.0, 1.0);
    emit settingsChanged();
}

void AppController::setCurrentPage(const QString& page) {
    if (m_currentPage == page)
        return;
    m_currentPage = page;
    emit currentPageChanged();
}

void AppController::setStatus(const QString& message) {
    m_statusMessage = qs(dz::core::redactSecrets(ss(message)));
    emit statusMessageChanged();
}

void AppController::logLine(const QString& level, const QString& message) {
    const QString safe = qs(dz::core::redactSecrets(ss(message)));
    const dz::core::LogLevel lvl = level == QStringLiteral("error")   ? dz::core::LogLevel::Error
                                   : level == QStringLiteral("warning") ? dz::core::LogLevel::Warning
                                   : level == QStringLiteral("debug")   ? dz::core::LogLevel::Debug
                                                                        : dz::core::LogLevel::Info;
    m_logger.log(lvl, ss(safe));
    const QString stamp =
        QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss"));
    m_diagnostics.append(QStringLiteral("[%1] %2: %3").arg(stamp, level.toUpper(), safe));
    while (m_diagnostics.size() > 500)
        m_diagnostics.removeFirst();
    emit diagnosticsChanged();
}

QString AppController::dataFilePath(const QString& fileName) const {
    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (dir.isEmpty())
        dir = QDir::homePath() + QStringLiteral("/.dzlivestudio");
    QDir().mkpath(dir);
    return dir + QLatin1Char('/') + fileName;
}

void AppController::loadSettings() {
    QFile file(dataFilePath(QStringLiteral("settings.json")));
    if (file.open(QIODevice::ReadOnly)) {
        const auto parsed = dz::core::JsonValue::parse(ss(QString::fromUtf8(file.readAll())));
        if (parsed.has_value()) {
            std::vector<std::string> errors;
            m_settings = dz::core::settingsFromJson(*parsed, &errors);
        }
    }
    // QSettings mirror for language/theme/performanceMode (quick prefs).
    QSettings qs;
    if (qs.contains(QStringLiteral("ui/language")))
        m_settings.language = ss(qs.value(QStringLiteral("ui/language")).toString());
    if (qs.contains(QStringLiteral("ui/theme")))
        m_settings.theme = ss(qs.value(QStringLiteral("ui/theme")).toString());
    if (qs.contains(QStringLiteral("ui/performanceMode")))
        m_settings.performanceMode = qs.value(QStringLiteral("ui/performanceMode")).toBool();
    m_settings.language =
        dz::core::languageCode(dz::core::parseLanguage(m_settings.language));
    if (m_settings.theme != "dark" && m_settings.theme != "light")
        m_settings.theme = "dark";
}

void AppController::persistSettings() {
    QFile file(dataFilePath(QStringLiteral("settings.json")));
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        file.write(QByteArray::fromStdString(dz::core::toJson(m_settings).stringify()));
    }
    QSettings qs;
    qs.setValue(QStringLiteral("ui/language"), language());
    qs.setValue(QStringLiteral("ui/theme"), theme());
    qs.setValue(QStringLiteral("ui/performanceMode"), m_settings.performanceMode);
}

void AppController::saveSettings() {
    const QStringList errors = settingsErrors();
    persistSettings();
    if (errors.isEmpty()) {
        setStatus(tr(QStringLiteral("settings_saved")));
        logLine(QStringLiteral("info"), QStringLiteral("Settings saved."));
    } else {
        setStatus(tr(QStringLiteral("settings_invalid")) + QStringLiteral(": ") +
                  errors.join(QStringLiteral(", ")));
        logLine(QStringLiteral("warning"),
                QStringLiteral("Settings saved with validation errors: ") +
                    errors.join(QStringLiteral(", ")));
    }
    emit settingsChanged();
}

QStringList AppController::settingsErrors() const {
    QStringList out;
    for (const std::string& e : m_settings.validate())
        out.append(qs(e));
    return out;
}

// ------------------------------------------------------------- settings ---
void AppController::setCanvasWidth(int v) { m_settings.canvasWidth = v; emit settingsChanged(); }
void AppController::setCanvasHeight(int v) { m_settings.canvasHeight = v; emit settingsChanged(); }
void AppController::setFps(int v) { m_settings.fps = v; emit settingsChanged(); }
void AppController::setVideoBitrateKbps(int v) { m_settings.videoBitrateKbps = v; emit settingsChanged(); }
void AppController::setAudioBitrateKbps(int v) { m_settings.audioBitrateKbps = v; emit settingsChanged(); }
void AppController::setEncoder(const QString& v) { m_settings.encoder = ss(v.trimmed()); emit settingsChanged(); }
void AppController::setAuthBrokerUrl(const QString& v) {
    m_settings.authBrokerUrl = ss(v.trimmed());
    emit settingsChanged();
    emit accountChanged();
    refreshCapabilities();
}
void AppController::setCommunityProviderEnabled(bool enabled) {
    if (m_settings.communityProviderEnabled == enabled)
        return;
    m_settings.communityProviderEnabled = enabled;
    m_communityProvider.setOptedIn(enabled);
    persistSettings();
    emit settingsChanged();
    refreshCapabilities();
    if (enabled) {
        QString reason;
        m_communityProvider.start(reason); // honest: connects nowhere
        setStatus(communityWarning());
        logLine(QStringLiteral("warning"), reason);
    } else {
        logLine(QStringLiteral("info"), QStringLiteral("Community provider disabled."));
    }
}
QString AppController::communityWarning() const { return tr(QStringLiteral("community_warning")); }
void AppController::setOverlayEnabled(bool enabled) {
    if (m_settings.overlayEnabled == enabled)
        return;
    m_settings.overlayEnabled = enabled;
    persistSettings();
    emit settingsChanged();
    if (enabled)
        startOverlay();
    else
        stopOverlay();
}
void AppController::setRecordingPath(const QString& v) { m_settings.recordingPath = ss(v.trimmed()); emit settingsChanged(); }
void AppController::setRecordingFormat(const QString& v) { m_settings.recordingFormat = ss(v.trimmed().toLower()); emit settingsChanged(); }
void AppController::setAlertCooldownMs(int v) {
    m_settings.alertCooldownMs = v;
    m_alertQueue.setCooldownMs(v);
    emit settingsChanged();
}

// ------------------------------------------------- capabilities / paths ---
void AppController::refreshCapabilities() {
    QVariantList list;
    for (const dz::core::Capability& cap : dz::core::defaultCapabilities()) {
        QVariantMap map;
        map.insert(QStringLiteral("id"), qs(cap.id));
        map.insert(QStringLiteral("name"), tr(qs(cap.id)));
        const QString state = qs(dz::core::capabilityStateName(cap.state));
        map.insert(QStringLiteral("state"), state);
        map.insert(QStringLiteral("stateText"), stateText(*this, state));
        // Localize each comma-separated reason key when present.
        QStringList reasons;
        for (const QString& key : qs(cap.reasonKey).split(QLatin1Char(','), Qt::SkipEmptyParts))
            reasons.append(tr(key.trimmed()));
        map.insert(QStringLiteral("reason"), reasons.join(QStringLiteral(", ")));
        list.append(map);
    }
    m_capabilities = list;
    emit capabilitiesChanged();
}

void AppController::refreshOutputPaths() {
    dz::core::OutputInputs inputs;
    inputs.partnerApproved = false;   // No TikTok partner approval in this build.
    inputs.accountApprovedA = false;
    inputs.liveStudioInstalled = false; // Not detected; reported honestly.
    inputs.virtualCameraReady = false;
    inputs.virtualAudioReady = false;
    inputs.hasRtmpUrl = dz::core::validateRtmpUrl(ss(m_rtmpUrl)).empty();
    inputs.hasStreamKey = m_hasStreamKey;
    inputs.engineAvailable = m_engine.state() == ObsEngine::State::Loaded ||
                             m_engine.state() == ObsEngine::State::Started;
    const std::array<dz::core::PathAssessment, 4> assessments = dz::core::assessPaths(inputs);
    const std::optional<dz::core::OutputPath> recommended = dz::core::recommendPath(assessments);
    const char* letters[4] = {"A", "B", "C", "D"};

    QVariantList list;
    m_recommendedPath.clear();
    for (std::size_t i = 0; i < assessments.size(); ++i) {
        const dz::core::PathAssessment& a = assessments[i];
        const QString letter = QString::fromLatin1(letters[i]);
        const bool isRecommended = recommended.has_value() && *recommended == a.path;
        if (isRecommended)
            m_recommendedPath = letter;
        const QString state = a.state == dz::core::PathState::Available    ? QStringLiteral("available")
                              : a.state == dz::core::PathState::NeedsAction ? QStringLiteral("needs_action")
                                                                            : QStringLiteral("unavailable");
        QStringList reasons;
        for (const QString& key : qs(a.reasonKey).split(QLatin1Char(','), Qt::SkipEmptyParts))
            reasons.append(tr(key.trimmed()));
        QVariantMap map;
        map.insert(QStringLiteral("id"), letter);
        map.insert(QStringLiteral("name"), tr(qs(dz::core::outputPathName(a.path))));
        map.insert(QStringLiteral("state"), state);
        map.insert(QStringLiteral("stateText"), stateText(*this, state));
        map.insert(QStringLiteral("reason"), reasons.join(QStringLiteral(", ")));
        map.insert(QStringLiteral("recommended"), isRecommended);
        map.insert(QStringLiteral("selected"), m_selectedOutputPath == letter);
        list.append(map);
    }
    m_outputPaths = list;
    emit outputPathsChanged();
}

void AppController::selectOutputPath(const QString& letter) {
    const QString id = letter.trimmed().toUpper();
    std::optional<dz::core::OutputPath> path;
    if (id == QStringLiteral("A")) path = dz::core::OutputPath::NativePartnerA;
    else if (id == QStringLiteral("B")) path = dz::core::OutputPath::VirtualCameraB;
    else if (id == QStringLiteral("C")) path = dz::core::OutputPath::ManualRtmpC;
    else if (id == QStringLiteral("D")) path = dz::core::OutputPath::LocalD;
    if (!path.has_value())
        return;
    dz::core::OutputInputs inputs;
    inputs.hasRtmpUrl = dz::core::validateRtmpUrl(ss(m_rtmpUrl)).empty();
    inputs.hasStreamKey = m_hasStreamKey;
    inputs.engineAvailable = m_engine.state() == ObsEngine::State::Loaded ||
                             m_engine.state() == ObsEngine::State::Started;
    const auto assessments = dz::core::assessPaths(inputs);
    m_outputSelector.setLive(m_isLive);
    if (m_outputSelector.select(*path, assessments)) {
        m_selectedOutputPath = id;
        setStatus(tr(QStringLiteral("selected")) + QStringLiteral(": ") + id);
        logLine(QStringLiteral("info"), QStringLiteral("Output path selected: ") + id);
    } else {
        setStatus(tr(QStringLiteral("unavailable")) + QStringLiteral(": ") + id +
                  QStringLiteral(" — ") + tr(QStringLiteral("needs_action")));
        logLine(QStringLiteral("warning"),
                QStringLiteral("Output path ") + id +
                    QStringLiteral(" is not available and was not selected."));
    }
    refreshOutputPaths();
}

void AppController::refreshPreflight() {
    const bool hasUrl = dz::core::validateRtmpUrl(ss(m_rtmpUrl)).empty();
    const bool engineAvailable = m_engine.state() == ObsEngine::State::Loaded ||
                                 m_engine.state() == ObsEngine::State::Started;
    QVariantList list;
    const auto appendReport = [this, &list](const dz::core::PreflightReport& report,
                                            const QString& group) {
        for (const dz::core::PreflightCheck& check : report.checks) {
            QVariantMap map;
            map.insert(QStringLiteral("group"), group);
            map.insert(QStringLiteral("id"), qs(check.id));
            map.insert(QStringLiteral("name"), tr(qs(check.id)));
            const QString state = qs(dz::core::capabilityStateName(check.state));
            map.insert(QStringLiteral("state"), state);
            map.insert(QStringLiteral("stateText"), stateText(*this, state));
            map.insert(QStringLiteral("reason"), tr(qs(check.detailKey)));
            list.append(map);
        }
    };
    appendReport(dz::core::evaluatePathC(hasUrl, m_hasStreamKey, engineAvailable),
                 QStringLiteral("C"));
    appendReport(dz::core::evaluatePathB(false, false, false, false), QStringLiteral("B"));
    m_preflight = list;
    emit preflightChanged();
}

// ---------------------------------------------------------------- scenes ---
void AppController::loadScenes() {
    QFile file(dataFilePath(QStringLiteral("scenes.json")));
    if (file.open(QIODevice::ReadOnly)) {
        const auto parsed = dz::core::JsonValue::parse(ss(QString::fromUtf8(file.readAll())));
        if (parsed.has_value())
            m_scenes = dz::core::sceneCollectionFromJson(*parsed);
    }
    if (m_scenes.scenes.empty()) {
        dz::core::Scene scene;
        scene.id = ss(QUuid::createUuid().toString(QUuid::WithoutBraces));
        scene.name = "Scene 1";
        m_scenes.addScene(scene);
        m_scenes.setActiveScene(scene.id);
    }
    if (m_scenes.activeSceneId.empty() && !m_scenes.scenes.empty())
        m_scenes.setActiveScene(m_scenes.scenes.front().id);
}

void AppController::persistScenes() {
    QFile file(dataFilePath(QStringLiteral("scenes.json")));
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        file.write(QByteArray::fromStdString(dz::core::toJson(m_scenes).stringify()));
}

QVariantList AppController::scenes() const {
    QVariantList list;
    for (const dz::core::Scene& scene : m_scenes.scenes) {
        QVariantMap map;
        map.insert(QStringLiteral("id"), qs(scene.id));
        map.insert(QStringLiteral("name"), qs(scene.name));
        map.insert(QStringLiteral("active"), scene.id == m_scenes.activeSceneId);
        map.insert(QStringLiteral("sourceCount"), static_cast<int>(scene.sources.size()));
        list.append(map);
    }
    return list;
}

QString AppController::activeSceneId() const { return qs(m_scenes.activeSceneId); }

QVariantList AppController::activeSources() const {
    QVariantList list;
    const dz::core::Scene* scene = m_scenes.findScene(m_scenes.activeSceneId);
    if (scene == nullptr)
        return list;
    for (const dz::core::SceneSource& source : scene->sources) {
        QVariantMap map;
        map.insert(QStringLiteral("id"), qs(source.id));
        map.insert(QStringLiteral("name"), qs(source.name));
        map.insert(QStringLiteral("kind"), qs(dz::core::sourceKindName(source.kind)));
        map.insert(QStringLiteral("visible"), source.visible);
        map.insert(QStringLiteral("locked"), source.locked);
        list.append(map);
    }
    return list;
}

void AppController::addScene(const QString& name) {
    dz::core::Scene scene;
    scene.id = ss(QUuid::createUuid().toString(QUuid::WithoutBraces));
    scene.name = ss(name.trimmed().isEmpty()
                        ? QStringLiteral("Scene %1").arg(m_scenes.scenes.size() + 1)
                        : name.trimmed());
    if (m_scenes.addScene(scene)) {
        m_scenes.setActiveScene(scene.id);
        persistScenes();
        emit scenesChanged();
    }
}

void AppController::renameScene(const QString& sceneId, const QString& name) {
    if (name.trimmed().isEmpty())
        return;
    if (m_scenes.renameScene(ss(sceneId), ss(name.trimmed()))) {
        persistScenes();
        emit scenesChanged();
    }
}

void AppController::removeScene(const QString& sceneId) {
    if (m_scenes.removeScene(ss(sceneId))) {
        if (m_scenes.activeSceneId.empty() && !m_scenes.scenes.empty())
            m_scenes.setActiveScene(m_scenes.scenes.front().id);
        persistScenes();
        emit scenesChanged();
    }
}

void AppController::setActiveScene(const QString& sceneId) {
    if (m_scenes.setActiveScene(ss(sceneId))) {
        persistScenes();
        emit scenesChanged();
    }
}

void AppController::addSource(const QString& kind) {
    if (m_scenes.activeSceneId.empty())
        return;
    dz::core::SceneSource source;
    source.id = ss(QUuid::createUuid().toString(QUuid::WithoutBraces));
    source.kind = dz::core::parseSourceKind(ss(kind.trimmed()));
    source.name = qs(dz::core::sourceKindName(source.kind));
    source.visible = true;
    source.width = m_settings.canvasWidth;
    source.height = m_settings.canvasHeight;
    if (m_scenes.addSource(m_scenes.activeSceneId, source)) {
        persistScenes();
        emit scenesChanged();
        logLine(QStringLiteral("info"),
                QStringLiteral("Source added to scene: ") + qs(source.name));
    }
}

void AppController::toggleSourceVisible(const QString& sourceId) {
    dz::core::Scene* scene = m_scenes.findScene(m_scenes.activeSceneId);
    if (scene == nullptr)
        return;
    for (dz::core::SceneSource& source : scene->sources) {
        if (source.id == ss(sourceId)) {
            source.visible = !source.visible;
            persistScenes();
            emit scenesChanged();
            return;
        }
    }
}

void AppController::removeSource(const QString& sourceId) {
    if (m_scenes.removeSource(m_scenes.activeSceneId, ss(sourceId))) {
        persistScenes();
        emit scenesChanged();
    }
}

// ------------------------------------------------------------ RTMP / key ---
void AppController::setRtmpUrl(const QString& url) {
    const QString trimmed = url.trimmed();
    if (m_rtmpUrl == trimmed)
        return;
    m_rtmpUrl = trimmed;
    // Persist only a valid URL (a valid URL has no embedded credentials/key).
    QSettings qs;
    if (dz::core::validateRtmpUrl(ss(m_rtmpUrl)).empty())
        qs.setValue(QStringLiteral("rtmp/url"), m_rtmpUrl);
    else
        qs.remove(QStringLiteral("rtmp/url"));
    emit rtmpChanged();
    refreshOutputPaths();
    refreshPreflight();
}

bool AppController::credentialStoreAvailable() const { return CredentialStore::isAvailable(); }

QString AppController::maskedStreamKey() const {
    return m_hasStreamKey ? qs(dz::core::maskStreamKey("stored")) : QString();
}

bool AppController::saveStreamKey(const QString& key) {
    const QString trimmed = key.trimmed();
    if (!dz::core::isValidStreamKey(ss(trimmed))) {
        setStatus(tr(QStringLiteral("needs_stream_key")));
        logLine(QStringLiteral("warning"),
                QStringLiteral("Stream key rejected by validation (value not logged)."));
        return false;
    }
    if (!CredentialStore::store(CredentialStore::rtmpStreamKeyTarget(), trimmed)) {
        setStatus(tr(QStringLiteral("credential_store_unavailable")));
        logLine(QStringLiteral("error"),
                QStringLiteral("Could not store stream key in Credential Manager."));
        return false;
    }
    m_hasStreamKey = true;
    emit rtmpChanged();
    refreshOutputPaths();
    refreshPreflight();
    setStatus(tr(QStringLiteral("stream_key_saved")));
    logLine(QStringLiteral("info"), QStringLiteral("Stream key stored in Credential Manager."));
    return true;
}

void AppController::clearStreamKey() {
    CredentialStore::remove(CredentialStore::rtmpStreamKeyTarget());
    m_hasStreamKey = CredentialStore::exists(CredentialStore::rtmpStreamKeyTarget());
    emit rtmpChanged();
    refreshOutputPaths();
    refreshPreflight();
    logLine(QStringLiteral("info"), QStringLiteral("Stream key cleared."));
}

// -------------------------------------------------------------- streaming ---
QString AppController::engineState() const {
    switch (m_engine.state()) {
        case ObsEngine::State::Unavailable: return QStringLiteral("unavailable");
        case ObsEngine::State::Loaded: return QStringLiteral("loaded");
        case ObsEngine::State::Started: return QStringLiteral("started");
        case ObsEngine::State::Failed: return QStringLiteral("failed");
    }
    return QStringLiteral("unavailable");
}

void AppController::startStream() {
    if (m_isLive)
        return;
    const std::vector<std::string> urlErrors = dz::core::validateRtmpUrl(ss(m_rtmpUrl));
    if (!urlErrors.empty()) {
        m_streamStatus = tr(QStringLiteral("needs_rtmp_url")) + QStringLiteral(" (") +
                         qs(urlErrors.front()) + QLatin1Char(')');
        emit streamStateChanged();
        setStatus(m_streamStatus);
        logLine(QStringLiteral("warning"), QStringLiteral("Start live blocked: invalid RTMP URL."));
        return;
    }
    QString key;
    if (!CredentialStore::read(CredentialStore::rtmpStreamKeyTarget(), key) || key.isEmpty()) {
        m_streamStatus = tr(QStringLiteral("needs_stream_key"));
        emit streamStateChanged();
        setStatus(m_streamStatus);
        logLine(QStringLiteral("warning"), QStringLiteral("Start live blocked: no stream key."));
        return;
    }
    QString reason;
    if (m_engine.state() == ObsEngine::State::Loaded)
        m_engine.tryStartup(reason);
    const bool started = m_engine.startRtmp(m_rtmpUrl, key, reason);
    key.fill(QChar('\0'));
    key.clear();
    m_isLive = started; // Only true if the engine really started an output.
    m_outputSelector.setLive(m_isLive);
    m_streamStatus = started ? tr(QStringLiteral("live")) : reason;
    emit streamStateChanged();
    setStatus(m_streamStatus);
    logLine(started ? QStringLiteral("info") : QStringLiteral("warning"),
            QStringLiteral("Start live: ") + m_streamStatus);
    refreshOutputPaths();
    refreshPreflight();
}

void AppController::stopStream() {
    m_engine.stopOutputs();
    m_isLive = false;
    m_outputSelector.setLive(false);
    m_streamStatus = tr(QStringLiteral("offline"));
    emit streamStateChanged();
    logLine(QStringLiteral("info"), QStringLiteral("Stream stopped (was not live unless engine had started)."));
}

void AppController::startRecording() {
    if (m_isRecording)
        return;
    QString reason;
    if (m_engine.state() == ObsEngine::State::Loaded)
        m_engine.tryStartup(reason);
    const bool started = m_engine.startRecording(recordingPath(), reason);
    m_isRecording = started;
    m_recordingStatus = started ? tr(QStringLiteral("recording")) : reason;
    emit streamStateChanged();
    setStatus(m_recordingStatus);
    logLine(started ? QStringLiteral("info") : QStringLiteral("warning"),
            QStringLiteral("Start recording: ") + m_recordingStatus);
}

void AppController::stopRecording() {
    m_engine.stopOutputs();
    m_isRecording = false;
    m_recordingStatus = tr(QStringLiteral("offline"));
    emit streamStateChanged();
}

// ----------------------------------------------------------------- events ---
void AppController::generateTestEvent(const QString& kind) {
    handleEvent(m_testProvider.makeEvent(kind));
}

void AppController::handleEvent(AppEvent event) {
    event.sequence = ++m_eventSequence;
    if (event.timestampMs == 0)
        event.timestampMs = QDateTime::currentMSecsSinceEpoch();

    dz::core::LiveEvent core;
    core.type = dz::core::parseEventType(ss(event.type == QStringLiteral("chat")
                                                ? QStringLiteral("comment")
                                                : event.type));
    core.source = event.isTest ? dz::core::EventSource::Test
                  : event.source == QStringLiteral("community")
                      ? dz::core::EventSource::Community
                      : dz::core::EventSource::Official;
    core.id = std::to_string(event.sequence);
    core.username = ss(event.user);
    core.displayName = ss(event.displayName);
    core.text = ss(event.message);
    core.giftName = ss(event.giftName);
    core.giftCount = event.giftCount;
    core.giftValue = event.coins;
    core.likeCount = event.likeCount;
    core.viewerCount = event.viewerCount;
    core.timestampMs = event.timestampMs;

    // Leaderboards: real board never receives test events (core enforces it);
    // the labeled TEST board exists only so the pipeline can be exercised.
    m_leaderboard.addEvent(core);
    m_testLeaderboard.addEvent(core);
    emit leaderboardChanged();
    refreshLeaderboardSnapshot();

    if (core.type == dz::core::EventType::Comment) {
        QVariantMap map;
        map.insert(QStringLiteral("user"), event.user);
        map.insert(QStringLiteral("displayName"), event.displayName);
        map.insert(QStringLiteral("message"), event.message);
        map.insert(QStringLiteral("isTest"), event.isTest);
        map.insert(QStringLiteral("time"),
                   QDateTime::fromMSecsSinceEpoch(event.timestampMs)
                       .toString(QStringLiteral("HH:mm:ss")));
        m_chatMessages.append(map);
        while (m_chatMessages.size() > 200)
            m_chatMessages.removeFirst();
        emit chatChanged();
    }

    if (core.type == dz::core::EventType::ViewerCount) {
        m_viewerCount = event.viewerCount;
        m_overlay.setViewerCount(m_viewerCount);
        emit viewerCountChanged();
    }

    if (core.type == dz::core::EventType::Follow || core.type == dz::core::EventType::Gift ||
        core.type == dz::core::EventType::Subscribe || core.type == dz::core::EventType::Join) {
        dz::core::Alert alert;
        alert.id = std::to_string(event.sequence);
        alert.type = core.type;
        alert.title = ss((event.isTest ? QStringLiteral("TEST ") : QString()) +
                         qs(dz::core::eventTypeName(core.type)));
        alert.body = ss(event.displayName.isEmpty() ? event.user : event.displayName);
        if (!event.giftName.isEmpty())
            alert.body += " — " + ss(event.giftName);
        alert.priority = core.type == dz::core::EventType::Gift ? 10 : 5;
        alert.timestampMs = event.timestampMs;
        if (m_alertQueue.push(alert, event.timestampMs)) {
            QVariantMap map;
            map.insert(QStringLiteral("id"), qs(alert.id));
            map.insert(QStringLiteral("type"), qs(dz::core::eventTypeName(alert.type)));
            map.insert(QStringLiteral("title"), qs(alert.title));
            map.insert(QStringLiteral("body"), qs(alert.body));
            map.insert(QStringLiteral("isTest"), event.isTest);
            m_alerts.append(map);
            emit alertsChanged();
        }
    }

    // Overlay feed: core LiveEvent JSON, with numeric id for since-polling.
    dz::core::JsonValue json = dz::core::toJson(core);
    json.set("id", dz::core::JsonValue(static_cast<long long>(event.sequence)));
    m_overlay.pushEventJson(event.sequence, qs(json.stringify()));
}

QVariantList AppController::boardToVariant(
    const std::vector<dz::core::Leaderboard::Entry>& entries, bool isTest) const {
    QVariantList list;
    for (const dz::core::Leaderboard::Entry& entry : entries) {
        QVariantMap map;
        map.insert(QStringLiteral("username"), qs(entry.username));
        map.insert(QStringLiteral("displayName"), qs(entry.displayName));
        map.insert(QStringLiteral("avatarUrl"), qs(entry.avatarUrl));
        map.insert(QStringLiteral("score"), static_cast<qint64>(entry.score));
        map.insert(QStringLiteral("isTest"), isTest);
        list.append(map);
    }
    return list;
}

QVariantList AppController::topGifters() const {
    const auto real = m_leaderboard.topGifters(10);
    if (!real.empty())
        return boardToVariant(real, false);
    return boardToVariant(m_testLeaderboard.topGifters(10), true);
}

QVariantList AppController::topLikers() const {
    const auto real = m_leaderboard.topLikers(10);
    if (!real.empty())
        return boardToVariant(real, false);
    return boardToVariant(m_testLeaderboard.topLikers(10), true);
}

void AppController::refreshLeaderboardSnapshot() {
    const auto entriesJson = [](const std::vector<dz::core::Leaderboard::Entry>& entries,
                                bool isTest) {
        dz::core::JsonValue array = dz::core::JsonValue::array();
        for (const dz::core::Leaderboard::Entry& entry : entries) {
            dz::core::JsonValue obj = dz::core::JsonValue::object();
            obj.set("username", entry.username);
            obj.set("displayName", entry.displayName);
            obj.set("avatarUrl", entry.avatarUrl);
            obj.set("score", dz::core::JsonValue(static_cast<long long>(entry.score)));
            obj.set("isTest", dz::core::JsonValue(isTest));
            array.push(obj);
        }
        return array;
    };
    const auto realGifters = m_leaderboard.topGifters(10);
    const auto realLikers = m_leaderboard.topLikers(10);
    dz::core::JsonValue root = dz::core::JsonValue::object();
    root.set("gifters", realGifters.empty()
                            ? entriesJson(m_testLeaderboard.topGifters(10), true)
                            : entriesJson(realGifters, false));
    root.set("likers", realLikers.empty()
                           ? entriesJson(m_testLeaderboard.topLikers(10), true)
                           : entriesJson(realLikers, false));
    m_overlay.setLeaderboardJson(qs(root.stringify()));
}

void AppController::clearChat() {
    m_chatMessages.clear();
    emit chatChanged();
}

void AppController::dismissAlert() {
    m_alertQueue.popNext();
    if (!m_alerts.isEmpty())
        m_alerts.removeFirst();
    emit alertsChanged();
}

void AppController::clearAlerts() {
    m_alertQueue.clear();
    m_alerts.clear();
    emit alertsChanged();
}

// ------------------------------------------------------------- performance ---
void AppController::refreshPerformance() {
    const SystemSample sample = m_monitor.sample();
    m_perfValid = sample.valid;
    if (sample.valid) {
        m_cpuPercent = sample.cpuPercent;
        m_processCpuPercent = sample.processCpuPercent;
        m_memoryPercent = sample.memoryPercent;
        m_usedMemoryMb = static_cast<double>(sample.usedMemoryMb);
        m_totalMemoryMb = static_cast<double>(sample.totalMemoryMb);
        dz::core::PerfSample core;
        core.timestampMs = QDateTime::currentMSecsSinceEpoch();
        core.cpuPercent = sample.cpuPercent;
        core.ramUsedMb = m_usedMemoryMb;
        core.ramTotalMb = m_totalMemoryMb;
        m_perfHistory.push(dz::core::validateSample(core));
        m_cpuHistory.push_back(sample.cpuPercent);
        while (m_cpuHistory.size() > 60)
            m_cpuHistory.pop_front();
    }
    emit performanceChanged();
}

QVariantList AppController::perfHistory() const {
    QVariantList list;
    for (double value : m_cpuHistory)
        list.append(value);
    return list;
}

// ------------------------------------------------------- diagnostics/misc ---
void AppController::copyText(const QString& text) {
    if (QClipboard* clipboard = QGuiApplication::clipboard())
        clipboard->setText(text);
    setStatus(tr(QStringLiteral("copied")));
}

void AppController::copyDiagnostics() { copyText(m_diagnostics.join(QLatin1Char('\n'))); }

// ---------------------------------------------------------------- overlay ---
void AppController::startOverlay() {
    QString error;
    if (m_overlay.start(error)) {
        logLine(QStringLiteral("info"),
                QStringLiteral("Overlay server started on 127.0.0.1 port %1 (token in URL).")
                    .arg(m_overlay.port()));
    } else {
        logLine(QStringLiteral("error"),
                QStringLiteral("Overlay server failed to start: ") + error);
        setStatus(error);
    }
    emit overlayChanged();
}

void AppController::stopOverlay() {
    m_overlay.stop();
    logLine(QStringLiteral("info"), QStringLiteral("Overlay server stopped."));
    emit overlayChanged();
}

QString AppController::widgetUrl(const QString& widgetId) const {
    return m_overlay.widgetUrl(widgetId);
}

QVariantList AppController::widgets() const {
    QVariantList list;
    const std::vector<dz::core::WidgetManifest> manifests = dz::core::builtinManifests();
    if (manifests.empty()) {
        for (const QString& id : OverlayServer::knownWidgetIds()) {
            QVariantMap map;
            map.insert(QStringLiteral("id"), id);
            map.insert(QStringLiteral("name"), id);
            map.insert(QStringLiteral("requiredEvents"), QString());
            map.insert(QStringLiteral("url"), m_overlay.widgetUrl(id));
            list.append(map);
        }
        return list;
    }
    for (const dz::core::WidgetManifest& manifest : manifests) {
        QVariantMap map;
        map.insert(QStringLiteral("id"), qs(manifest.id));
        map.insert(QStringLiteral("name"), tr(qs(manifest.nameKey)));
        QStringList required;
        for (const std::string& e : manifest.requiredEvents)
            required.append(qs(e));
        map.insert(QStringLiteral("requiredEvents"), required.join(QStringLiteral(", ")));
        map.insert(QStringLiteral("url"), m_overlay.widgetUrl(qs(manifest.id)));
        list.append(map);
    }
    return list;
}

// ---------------------------------------------------------------- account ---
QString AppController::accountReason() const { return m_officialProvider.unavailableReason(); }

QString AppController::qrState() const {
    return authBrokerUrl().isEmpty() ? QStringLiteral("needs_setup")
                                     : QStringLiteral("broker_not_verified");
}

void AppController::accountQrClicked() {
    // Never opens a password prompt. QR login needs a deployed Auth Broker
    // plus TikTok approval; report exactly which piece is missing.
    const QString message = authBrokerUrl().isEmpty()
                                ? tr(QStringLiteral("qr_needs_broker"))
                                : tr(QStringLiteral("qr_broker_explain"));
    setStatus(message);
    logLine(QStringLiteral("warning"), QStringLiteral("QR login requested: ") + message);
    emit accountChanged();
}
