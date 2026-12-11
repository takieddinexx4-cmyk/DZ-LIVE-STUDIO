// SPDX-License-Identifier: GPL-2.0-or-later
#include "dz/i18n.hpp"

namespace dz::core {
namespace {
struct Row { const char* key; const char* ar; const char* en; const char* fr; };
const Row kRows[] = {
    // Navigation
    {"dashboard", "لوحة التحكم", "Dashboard", "Tableau de bord"},
    {"studio", "الاستوديو", "Studio", "Studio"},
    {"scenes", "المشاهد", "Scenes", "Scènes"},
    {"sources", "المصادر", "Sources", "Sources"},
    {"audio", "الصوت", "Audio", "Audio"},
    {"stream", "البث", "Stream", "Diffusion"},
    {"chat", "الدردشة", "Chat", "Discussion"},
    {"alerts", "التنبيهات", "Alerts", "Alertes"},
    {"overlays", "التراكبات", "Overlays", "Superpositions"},
    {"recordings", "التسجيلات", "Recordings", "Enregistrements"},
    {"performance", "الأداء", "Performance", "Performance"},
    {"account", "الحساب", "Account", "Compte"},
    {"settings", "الإعدادات", "Settings", "Paramètres"},
    {"diagnostics", "التشخيص", "Diagnostics", "Diagnostic"},
    // States
    {"available", "متاح", "Available", "Disponible"},
    {"unavailable", "غير متاح", "Unavailable", "Indisponible"},
    {"needs_setup", "يحتاج إلى إعداد", "Needs setup", "Configuration requise"},
    {"unknown", "غير معروف", "Unknown", "Inconnu"},
    {"live", "مباشر", "Live", "En direct"},
    {"offline", "غير متصل", "Offline", "Hors ligne"},
    {"ready", "جاهز", "Ready", "Prêt"},
    {"connecting", "جارٍ الاتصال", "Connecting", "Connexion en cours"},
    // Actions
    {"start_live", "بدء البث المباشر", "Start live", "Démarrer le direct"},
    {"end_live", "إنهاء البث", "End live", "Terminer le direct"},
    {"start_recording", "بدء التسجيل", "Start recording", "Démarrer l'enregistrement"},
    {"stop_recording", "إيقاف التسجيل", "Stop recording", "Arrêter l'enregistrement"},
    {"how_can_i_stream", "كيف يمكنني البث؟", "How can I stream?", "Comment diffuser ?"},
    {"login_qr", "تسجيل الدخول برمز QR", "Log in with QR code", "Se connecter par QR code"},
    {"logout", "تسجيل الخروج", "Log out", "Se déconnecter"},
    // Reasons
    {"awaiting_tiktok_approval", "بانتظار موافقة TikTok", "Awaiting TikTok approval",
     "En attente de l'approbation de TikTok"},
    {"needs_auth_broker", "يحتاج إلى وسيط مصادقة", "Needs an auth broker",
     "Nécessite un courtier d'authentification"},
    {"community_disabled", "مزود المجتمع معطّل", "Community provider is disabled",
     "Le fournisseur communautaire est désactivé"},
    {"engine_unavailable", "محرك البث غير متاح", "Streaming engine unavailable",
     "Moteur de diffusion indisponible"},
    {"virtual_camera_not_installed", "الكاميرا الافتراضية غير مثبتة",
     "Virtual camera not installed", "Caméra virtuelle non installée"},
    {"test_event", "حدث تجريبي", "Test event", "Événement de test"},
    {"virtual_audio_not_ready", "الصوت الافتراضي غير جاهز", "Virtual audio not ready",
     "Audio virtuel non prêt"},
    {"live_studio_not_installed", "TikTok LIVE Studio غير مثبت",
     "TikTok LIVE Studio not installed", "TikTok LIVE Studio non installé"},
    {"needs_rtmp_url", "يحتاج إلى رابط RTMP", "Needs an RTMP URL", "Nécessite une URL RTMP"},
    {"needs_stream_key", "يحتاج إلى مفتاح البث", "Needs a stream key",
     "Nécessite une clé de diffusion"},
    {"needs_rtmp_url_and_stream_key", "يحتاج إلى رابط RTMP ومفتاح البث",
     "Needs an RTMP URL and a stream key", "Nécessite une URL RTMP et une clé de diffusion"},
    {"resolution_mismatch", "عدم تطابق الدقة", "Resolution mismatch",
     "Résolution non concordante"},
    {"not_checked", "لم يتم التحقق بعد", "Not checked yet", "Pas encore vérifié"},
    // General UI
    {"app_name", "DZ LIVE STUDIO", "DZ LIVE STUDIO", "DZ LIVE STUDIO"},
    {"add_scene", "إضافة مشهد", "Add scene", "Ajouter une scène"},
    {"add_source", "إضافة مصدر", "Add source", "Ajouter une source"},
    {"remove", "حذف", "Remove", "Supprimer"},
    {"rename", "إعادة تسمية", "Rename", "Renommer"},
    {"save", "حفظ", "Save", "Enregistrer"},
    {"cancel", "إلغاء", "Cancel", "Annuler"},
    {"language", "اللغة", "Language", "Langue"},
    {"theme", "المظهر", "Theme", "Thème"},
    {"dark", "داكن", "Dark", "Sombre"},
    {"light", "فاتح", "Light", "Clair"},
    {"viewers", "المشاهدون", "Viewers", "Spectateurs"},
    {"followers", "المتابعون", "Followers", "Abonnés"},
    {"gifts", "الهدايا", "Gifts", "Cadeaux"},
    {"likes", "الإعجاب", "Likes", "Mentions J'aime"},
    {"top_gifters", "أفضل الداعمين", "Top gifters", "Meilleurs donateurs"},
    {"top_likers", "أكثر المعجبين", "Top likers", "Meilleurs soutiens"},
    {"no_events_yet", "لا توجد أحداث بعد", "No events yet", "Aucun événement pour le moment"},
    {"output_path", "مسار الإخراج", "Output path", "Chemin de sortie"},
    {"preflight", "فحص ما قبل البث", "Preflight check", "Vérification avant diffusion"},
};
} // namespace

Language parseLanguage(std::string_view code) {
    if (code == "en" || code.rfind("en", 0) == 0) return Language::English;
    if (code == "fr" || code.rfind("fr", 0) == 0) return Language::French;
    return Language::Arabic;
}

std::string languageCode(Language language) {
    switch (language) {
        case Language::Arabic: return "ar";
        case Language::English: return "en";
        case Language::French: return "fr";
    }
    return "ar";
}

bool isRtl(Language language) { return language == Language::Arabic; }

std::string tr(Language language, std::string_view key) {
    for (const auto& row : kRows) {
        if (key == row.key) {
            const char* text = language == Language::Arabic ? row.ar
                               : language == Language::French ? row.fr : row.en;
            if (text && text[0] != '\0') return text;
            return row.en;
        }
    }
    return std::string(key);
}

std::vector<std::string> translationKeys() {
    std::vector<std::string> keys;
    for (const auto& row : kRows) keys.emplace_back(row.key);
    return keys;
}

} // namespace dz::core
