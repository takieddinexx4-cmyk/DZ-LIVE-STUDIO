// SPDX-License-Identifier: GPL-2.0-or-later
#include "dz/settings.hpp"

namespace dz::core {

std::vector<std::string> AppSettings::validate() const {
    std::vector<std::string> errors;
    if (language != "ar" && language != "en" && language != "fr")
        errors.push_back("invalid_language");
    if (theme != "dark" && theme != "light") errors.push_back("invalid_theme");
    if (glassOpacity < 0.0 || glassOpacity > 1.0) errors.push_back("invalid_glass_opacity");
    if (canvasWidth < 160 || canvasWidth > 7680) errors.push_back("invalid_canvas_width");
    if (canvasHeight < 160 || canvasHeight > 7680) errors.push_back("invalid_canvas_height");
    if (fps < 1 || fps > 240) errors.push_back("invalid_fps");
    if (videoBitrateKbps < 100 || videoBitrateKbps > 50000)
        errors.push_back("invalid_video_bitrate");
    if (audioBitrateKbps < 32 || audioBitrateKbps > 512)
        errors.push_back("invalid_audio_bitrate");
    if (encoder.empty()) errors.push_back("invalid_encoder");
    if (recordingFormat != "mp4" && recordingFormat != "mkv" && recordingFormat != "mov")
        errors.push_back("invalid_recording_format");
    if (!authBrokerUrl.empty() &&
        authBrokerUrl.rfind("https://", 0) != 0 && authBrokerUrl.rfind("http://localhost", 0) != 0 &&
        authBrokerUrl.rfind("http://127.0.0.1", 0) != 0)
        errors.push_back("invalid_auth_broker_url");
    if (alertCooldownMs < 0 || alertCooldownMs > 600000)
        errors.push_back("invalid_alert_cooldown");
    return errors;
}

JsonValue toJson(const AppSettings& s) {
    JsonValue v = JsonValue::object();
    v.set("language", s.language);
    v.set("theme", s.theme);
    v.set("performanceMode", JsonValue(s.performanceMode));
    v.set("glassOpacity", JsonValue(s.glassOpacity));
    v.set("canvasWidth", JsonValue(s.canvasWidth));
    v.set("canvasHeight", JsonValue(s.canvasHeight));
    v.set("fps", JsonValue(s.fps));
    v.set("videoBitrateKbps", JsonValue(s.videoBitrateKbps));
    v.set("audioBitrateKbps", JsonValue(s.audioBitrateKbps));
    v.set("encoder", s.encoder);
    v.set("recordingPath", s.recordingPath);
    v.set("recordingFormat", s.recordingFormat);
    v.set("authBrokerUrl", s.authBrokerUrl);
    v.set("communityProviderEnabled", JsonValue(s.communityProviderEnabled));
    v.set("overlayEnabled", JsonValue(s.overlayEnabled));
    v.set("alertCooldownMs", JsonValue(s.alertCooldownMs));
    return v;
}

AppSettings settingsFromJson(const JsonValue& v, std::vector<std::string>* errors) {
    AppSettings s;
    if (!v.isObject()) {
        if (errors) errors->push_back("not_an_object");
        return s;
    }
    auto bad = [&](const char* key) {
        if (errors) errors->push_back(std::string("wrong_type:") + key);
    };
    auto getString = [&](const char* key, std::string& dst) {
        if (const JsonValue* f = v.find(key)) {
            if (f->isString()) dst = f->asString(); else bad(key);
        }
    };
    auto getBool = [&](const char* key, bool& dst) {
        if (const JsonValue* f = v.find(key)) {
            if (f->isBool()) dst = f->asBool(); else bad(key);
        }
    };
    auto getInt = [&](const char* key, int& dst) {
        if (const JsonValue* f = v.find(key)) {
            if (f->isNumber()) dst = static_cast<int>(f->asInt()); else bad(key);
        }
    };
    getString("language", s.language);
    getString("theme", s.theme);
    getBool("performanceMode", s.performanceMode);
    if (const JsonValue* f = v.find("glassOpacity")) {
        if (f->isNumber()) s.glassOpacity = f->asNumber(); else bad("glassOpacity");
    }
    getInt("canvasWidth", s.canvasWidth);
    getInt("canvasHeight", s.canvasHeight);
    getInt("fps", s.fps);
    getInt("videoBitrateKbps", s.videoBitrateKbps);
    getInt("audioBitrateKbps", s.audioBitrateKbps);
    getString("encoder", s.encoder);
    getString("recordingPath", s.recordingPath);
    getString("recordingFormat", s.recordingFormat);
    getString("authBrokerUrl", s.authBrokerUrl);
    getBool("communityProviderEnabled", s.communityProviderEnabled);
    getBool("overlayEnabled", s.overlayEnabled);
    if (const JsonValue* f = v.find("alertCooldownMs")) {
        if (f->isNumber()) s.alertCooldownMs = f->asInt(); else bad("alertCooldownMs");
    }
    return s;
}

} // namespace dz::core
