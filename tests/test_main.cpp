// SPDX-License-Identifier: GPL-2.0-or-later
#include "test_harness.hpp"
#include "dz/alerts.hpp"
#include "dz/capability.hpp"
#include "dz/events.hpp"
#include "dz/i18n.hpp"
#include "dz/json.hpp"
#include "dz/leaderboard.hpp"
#include "dz/logging.hpp"
#include "dz/output_paths.hpp"
#include "dz/overlay.hpp"
#include "dz/performance.hpp"
#include "dz/preflight.hpp"
#include "dz/redaction.hpp"
#include "dz/rtmp.hpp"
#include "dz/scenes.hpp"
#include "dz/settings.hpp"
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>
#include <thread>

using namespace dz::core;

namespace {

void testJson() {
    auto v = parse(R"({"name":"DZ","n":42,"f":1.5,"b":true,"z":null,"arr":[1,"x",false]})");
    CHECK(v.has_value());
    CHECK(v->isObject());
    CHECK_EQ_STR(v->find("name")->asString(), "DZ");
    CHECK(v->find("n")->asNumber() == 42.0);
    CHECK(v->find("b")->asBool());
    CHECK(v->find("z")->isNull());
    CHECK(v->find("arr")->asArray().size() == 3);
    CHECK(v->find("missing") == nullptr);
    // Order preserved.
    CHECK_EQ_STR(v->asObject().front().first, "name");
    // Round-trip.
    auto v2 = parse(v->stringify());
    CHECK(v2.has_value() && *v2 == *v);
    // Arabic UTF-8 round-trip.
    JsonValue ar = JsonValue::object();
    ar.set("title", "أهلًا بك في البث");
    auto arBack = parse(ar.stringify());
    CHECK(arBack.has_value());
    CHECK_EQ_STR(arBack->find("title")->asString(), "أهلًا بك في البث");
    // \u escape incl. Arabic and surrogate pair.
    auto uni = parse(R"("\u0041\u0633\u0644\u0627\u0645")");
    CHECK(uni.has_value());
    CHECK_EQ_STR(uni->asString(), "Aسلام");
    auto emoji = parse(R"("\ud83d\ude00")");
    CHECK(emoji.has_value() && emoji->asString().size() == 4);
    // Escapes.
    auto esc = parse(R"("a\nb\"c\\d")");
    CHECK(esc.has_value());
    CHECK_EQ_STR(esc->asString(), "a\nb\"c\\d");
    CHECK_EQ_STR(JsonValue(std::string("a\nb")).stringify(), "\"a\\nb\"");
    // Numbers.
    CHECK(parse("-0.25e2")->asNumber() == -25.0);
    CHECK(!parse("01").has_value());
    CHECK(!parse("1.").has_value());
    CHECK(!parse("{").has_value());
    CHECK(!parse("[1,]").has_value());
    CHECK(!parse("tru").has_value());
    CHECK(!parse("").has_value());
    CHECK(!parse("{} garbage").has_value());
    CHECK(!parse(R"("bad\q")").has_value());
    // Depth limit.
    std::string deep(200, '[');
    deep += std::string(200, ']');
    CHECK(!parse(deep).has_value());
    std::string shallow(20, '[');
    shallow += "1";
    shallow += std::string(20, ']');
    CHECK(parse(shallow).has_value());
    // Defaults on wrong type.
    CHECK_EQ_STR(JsonValue(3.0).asString("fb"), "fb");
    CHECK(JsonValue("x").asNumber(7.0) == 7.0);
    CHECK(JsonValue().asBool(true));
    CHECK(JsonValue().asArray().empty());
    // set replaces, keeps order.
    JsonValue o = JsonValue::object();
    o.set("a", JsonValue(1));
    o.set("b", JsonValue(2));
    o.set("a", JsonValue(3));
    CHECK(o.asObject().size() == 2);
    CHECK(o.find("a")->asNumber() == 3.0);
    CHECK_EQ_STR(o.stringify(), "{\"a\":3,\"b\":2}");
    CHECK_EQ_STR(stringify(JsonValue::array()), "[]");
}

void testEvents() {
    LiveEvent e;
    e.type = EventType::Gift;
    e.source = EventSource::Community;
    e.id = "e1"; e.userId = "u1"; e.username = "sara"; e.displayName = "سارة";
    e.avatarUrl = "https://example.invalid/a.png";
    e.giftName = "Rose"; e.giftCount = 3; e.giftValue = 30; e.timestampMs = 1234;
    CHECK(!e.isTest());
    auto back = eventFromJson(toJson(e));
    CHECK(back.type == EventType::Gift);
    CHECK(back.source == EventSource::Community);
    CHECK_EQ_STR(back.displayName, "سارة");
    CHECK(back.giftCount == 3 && back.giftValue == 30 && back.timestampMs == 1234);
    CHECK(validateEvent(e).empty());
    // Missing numerics stay 0 (never invented).
    auto sparse = eventFromJson(*parse(R"({"type":"like","username":"x"})"));
    CHECK(sparse.likeCount == 0 && sparse.giftValue == 0 && sparse.viewerCount == 0);
    // Unknown type + negatives are errors.
    LiveEvent bad;
    bad.type = EventType::Unknown;
    bad.likeCount = -1;
    auto errs = validateEvent(bad);
    CHECK(errs.size() == 2);
    LiveEvent emptyComment;
    emptyComment.type = EventType::Comment;
    CHECK(!validateEvent(emptyComment).empty());
    // Names round-trip for every type.
    for (auto t : {EventType::Comment, EventType::Gift, EventType::Like, EventType::Follow,
                   EventType::Share, EventType::Join, EventType::ViewerCount,
                   EventType::Subscribe}) {
        CHECK(parseEventType(eventTypeName(t)) == t);
    }
    CHECK(parseEventType("nonsense") == EventType::Unknown);
    LiveEvent test;
    test.source = EventSource::Test;
    CHECK(test.isTest());
}

void testScenes() {
    SceneCollection c;
    Scene s1; s1.id = "s1"; s1.name = "Main";
    Scene s2; s2.id = "s2"; s2.name = "BRB";
    CHECK(c.addScene(s1));
    CHECK(c.addScene(s2));
    CHECK(!c.addScene(s1)); // duplicate id
    CHECK_EQ_STR(c.activeSceneId, "s1");
    CHECK(c.setActiveScene("s2"));
    CHECK(!c.setActiveScene("nope"));
    CHECK(c.renameScene("s2", "Break"));
    CHECK_EQ_STR(c.findScene("s2")->name, "Break");
    SceneSource cam;
    cam.id = "cam"; cam.name = "Camera"; cam.kind = SourceKind::Webcam;
    cam.x = 10; cam.y = 20; cam.width = 1080; cam.height = 1920; cam.opacity = 0.9;
    cam.settings.set("device", "front");
    SceneSource txt;
    txt.id = "txt"; txt.name = "Title"; txt.kind = SourceKind::Text;
    CHECK(c.addSource("s1", cam));
    CHECK(c.addSource("s1", txt));
    CHECK(!c.addSource("s1", cam)); // duplicate
    CHECK(!c.addSource("missing", txt));
    CHECK(c.moveSource("s1", "txt", 0));
    CHECK_EQ_STR(c.findScene("s1")->sources[0].id, "txt");
    CHECK(c.moveSource("s1", "txt", 99)); // clamped to end
    CHECK_EQ_STR(c.findScene("s1")->sources[1].id, "txt");
    CHECK(c.removeSource("s1", "txt"));
    CHECK(!c.removeSource("s1", "txt"));
    // Persistence round-trip incl. settings and Arabic name.
    c.renameScene("s1", "المشهد الرئيسي");
    auto json = toJson(c).stringify();
    auto restored = sceneCollectionFromJson(*parse(json));
    CHECK(restored.scenes.size() == 2);
    CHECK_EQ_STR(restored.activeSceneId, "s2");
    CHECK_EQ_STR(restored.findScene("s1")->name, "المشهد الرئيسي");
    const auto& src = restored.findScene("s1")->sources[0];
    CHECK(src.kind == SourceKind::Webcam);
    CHECK(src.opacity == 0.9);
    CHECK_EQ_STR(src.settings.find("device")->asString(), "front");
    CHECK_EQ_STR(toJson(restored).stringify(), json);
    // Removing active scene falls back to first remaining.
    CHECK(c.removeScene("s2"));
    CHECK_EQ_STR(c.activeSceneId, "s1");
    CHECK(c.removeScene("s1"));
    CHECK(c.activeSceneId.empty());
    // Every kind name round-trips.
    for (auto k : {SourceKind::DisplayCapture, SourceKind::WindowCapture,
                   SourceKind::GameCapture, SourceKind::Webcam, SourceKind::Image,
                   SourceKind::Media, SourceKind::Text, SourceKind::Color,
                   SourceKind::AudioInput, SourceKind::AudioOutput,
                   SourceKind::BrowserSource}) {
        CHECK(parseSourceKind(sourceKindName(k)) == k);
    }
}

void testSettings() {
    AppSettings s;
    CHECK(s.validate().empty());
    CHECK_EQ_STR(s.language, "ar");
    CHECK(s.authBrokerUrl.empty());
    CHECK(!s.communityProviderEnabled);
    auto back = settingsFromJson(toJson(s));
    CHECK_EQ_STR(back.language, "ar");
    CHECK(back.canvasWidth == 1080 && back.canvasHeight == 1920 && back.fps == 30);
    CHECK(std::fabs(back.glassOpacity - 0.85) < 1e-9);
    // Unknown fields ignored, wrong types -> default + error.
    std::vector<std::string> errors;
    auto parsed = settingsFromJson(
        *parse(R"({"language":"fr","fps":"fast","futureField":1,"theme":"light"})"), &errors);
    CHECK_EQ_STR(parsed.language, "fr");
    CHECK_EQ_STR(parsed.theme, "light");
    CHECK(parsed.fps == 30);
    CHECK(errors.size() == 1);
    // Validation catches bad values.
    AppSettings bad;
    bad.language = "xx"; bad.fps = 0; bad.glassOpacity = 2.0;
    bad.authBrokerUrl = "http://evil.example.com";
    auto v = bad.validate();
    CHECK(v.size() == 4);
    AppSettings local;
    local.authBrokerUrl = "http://localhost:8787";
    CHECK(local.validate().empty());
    AppSettings https;
    https.authBrokerUrl = "https://broker.example.com";
    CHECK(https.validate().empty());
}

void testOutputPaths() {
    // All 16 availability combinations of A/B/C/D.
    const OutputPath order[4] = {OutputPath::NativePartnerA, OutputPath::VirtualCameraB,
                                 OutputPath::ManualRtmpC, OutputPath::LocalD};
    for (int mask = 0; mask < 16; ++mask) {
        OutputInputs in;
        bool avail[4] = {(mask & 1) != 0, (mask & 2) != 0, (mask & 4) != 0, (mask & 8) != 0};
        in.partnerApproved = avail[0];
        in.accountApprovedA = avail[0];
        in.liveStudioInstalled = avail[1];
        in.virtualCameraReady = avail[1];
        in.virtualAudioReady = avail[1];
        in.hasRtmpUrl = avail[2];
        in.hasStreamKey = avail[2];
        in.engineAvailable = avail[3];
        auto a = assessPaths(in);
        for (int i = 0; i < 4; ++i) {
            CHECK(a[i].path == order[i]);
            if (avail[i]) CHECK(a[i].state == PathState::Available);
            else CHECK(a[i].state != PathState::Available);
        }
        auto rec = recommendPath(a);
        int firstAvail = -1;
        for (int i = 0; i < 4; ++i) if (avail[i]) { firstAvail = i; break; }
        if (firstAvail < 0) {
            CHECK(!rec.has_value());
        } else {
            CHECK(rec.has_value() && *rec == order[firstAvail]);
        }
        // Selector accepts exactly the available paths.
        for (int i = 0; i < 4; ++i) {
            OutputSelector sel;
            CHECK(sel.select(order[i], a) == avail[i]);
            if (avail[i]) CHECK(sel.selected() == order[i]);
        }
    }
    // A needs BOTH approvals.
    OutputInputs onlyPartner;
    onlyPartner.partnerApproved = true;
    CHECK(assessPaths(onlyPartner)[0].state == PathState::Unavailable);
    CHECK_EQ_STR(assessPaths(onlyPartner)[0].reasonKey, "awaiting_tiktok_approval");
    OutputInputs onlyAccount;
    onlyAccount.accountApprovedA = true;
    CHECK(assessPaths(onlyAccount)[0].state == PathState::Unavailable);
    // B reason lists missing pieces.
    OutputInputs b;
    b.liveStudioInstalled = true;
    auto ba = assessPaths(b)[1];
    CHECK(ba.state == PathState::NeedsAction);
    CHECK_CONTAINS(ba.reasonKey, "virtual_camera_not_installed");
    CHECK_CONTAINS(ba.reasonKey, "virtual_audio_not_ready");
    CHECK_NOT_CONTAINS(ba.reasonKey, "live_studio_not_installed");
    // C partial reasons.
    OutputInputs c1; c1.hasRtmpUrl = true;
    CHECK_EQ_STR(assessPaths(c1)[2].reasonKey, "needs_stream_key");
    OutputInputs c2; c2.hasStreamKey = true;
    CHECK_EQ_STR(assessPaths(c2)[2].reasonKey, "needs_rtmp_url");
    // D without engine.
    CHECK(assessPaths(OutputInputs{})[3].state == PathState::Unavailable);
    CHECK_EQ_STR(assessPaths(OutputInputs{})[3].reasonKey, "engine_unavailable");
    // Cannot switch while live.
    OutputInputs all;
    all.engineAvailable = true;
    all.hasRtmpUrl = true; all.hasStreamKey = true;
    auto aa = assessPaths(all);
    OutputSelector sel;
    CHECK(sel.select(OutputPath::ManualRtmpC, aa));
    sel.setLive(true);
    CHECK(!sel.select(OutputPath::LocalD, aa));
    CHECK(sel.selected() == OutputPath::ManualRtmpC);
    sel.setLive(false);
    CHECK(sel.select(OutputPath::LocalD, aa));
}

void testRedaction() {
    const std::string key = "live_9876543210_secretstreamkey";
    std::vector<std::string> samples = {
        "stream_key=" + key,
        "stream_key: " + key,
        "\"stream_key\": \"" + key + "\"",
        "STREAM_KEY=" + key + " other=1",
        "password=hunter2secret",
        "access_token=abc123tokenvalue",
        "refresh_token: xyz789tokenvalue",
        "client_secret=shhhsecretvalue",
        "token=tokvalue123",
        "key=" + key,
        "Authorization: Bearer abcdef1234567890token",
        "connecting rtmp://push.example.com/live/" + key + " now",
        "rtmps://push.example.com:1935/app/" + key,
        "blob a1b2c3d4e5f6a7b8c9d0e1f2a3b4c5d6e7f8 end",
    };
    for (const auto& s : samples) {
        std::string r = redactSecrets(s);
        CHECK_NOT_CONTAINS(r, key);
        CHECK_NOT_CONTAINS(r, "hunter2secret");
        CHECK_NOT_CONTAINS(r, "abc123tokenvalue");
        CHECK_NOT_CONTAINS(r, "xyz789tokenvalue");
        CHECK_NOT_CONTAINS(r, "shhhsecretvalue");
        CHECK_NOT_CONTAINS(r, "tokvalue123");
        CHECK_NOT_CONTAINS(r, "abcdef1234567890token");
        CHECK_NOT_CONTAINS(r, "a1b2c3d4e5f6a7b8c9d0e1f2a3b4c5d6e7f8");
        CHECK_CONTAINS(r, "****");
    }
    // RTMP host kept, key masked.
    std::string r = redactSecrets("rtmp://push.example.com/live/" + key);
    CHECK_CONTAINS(r, "rtmp://push.example.com/live/");
    // Innocent text survives.
    CHECK_EQ_STR(redactSecrets("monkey business as usual"), "monkey business as usual");
    CHECK_EQ_STR(redactSecrets("scene Main started"), "scene Main started");
    CHECK_EQ_STR(redactSecrets(""), "");
}

void testLogging() {
    Logger log(3);
    log.info("started stream_key=supersecretvalue");
    CHECK(log.size() == 1);
    CHECK_CONTAINS(log.entries()[0], "[INFO]");
    CHECK_NOT_CONTAINS(log.entries()[0], "supersecretvalue");
    log.setMinLevel(LogLevel::Warning);
    log.info("hidden");
    log.error("boom");
    CHECK(log.size() == 2);
    CHECK_CONTAINS(log.entries()[1], "[ERROR]");
    log.setMinLevel(LogLevel::Debug);
    log.debug("a"); log.debug("b"); log.debug("c");
    CHECK(log.size() == 3); // ring buffer capped
    CHECK_CONTAINS(log.entries().back(), "c");
    // Thread safety smoke test.
    Logger shared(1000);
    std::thread t1([&] { for (int i = 0; i < 200; ++i) shared.info("x"); });
    std::thread t2([&] { for (int i = 0; i < 200; ++i) shared.info("y"); });
    t1.join(); t2.join();
    CHECK(shared.size() == 400);
}

void testAlerts() {
    AlertQueue q(3, 3000);
    Alert a1{"1", EventType::Follow, "t", "b", 1, 0};
    Alert a2{"2", EventType::Follow, "t", "b", 1, 0};
    Alert gift{"3", EventType::Gift, "t", "b", 10, 0};
    Alert like{"4", EventType::Like, "t", "b", 5, 0};
    CHECK(q.push(a1, 1000));
    CHECK(!q.push(a2, 2000));  // same type within cooldown
    CHECK(q.push(gift, 2000)); // different type ok
    CHECK(q.push(like, 2000));
    CHECK(q.size() == 3);
    Alert extra{"5", EventType::Share, "t", "b", 1, 0};
    CHECK(!q.push(extra, 9000)); // full
    // Highest priority first.
    CHECK_EQ_STR(q.popNext()->id, "3");
    CHECK_EQ_STR(q.popNext()->id, "4");
    CHECK_EQ_STR(q.popNext()->id, "1");
    CHECK(!q.popNext().has_value());
    // After cooldown expires, same type accepted again.
    CHECK(q.push(a2, 1000 + 3000));
    // FIFO within equal priority.
    AlertQueue q2(10, 0);
    q2.push(Alert{"a", EventType::Follow, "", "", 5, 0}, 0);
    q2.push(Alert{"b", EventType::Gift, "", "", 5, 0}, 0);
    CHECK_EQ_STR(q2.popNext()->id, "a");
    q2.clear();
    CHECK(q2.empty());
    q2.setCooldownMs(1000);
    CHECK(q2.cooldownMs() == 1000);
}

void testLeaderboard() {
    Leaderboard board; // test events excluded by default
    LiveEvent g;
    g.type = EventType::Gift; g.userId = "u1"; g.username = "sara";
    g.giftValue = 50; g.giftCount = 5;
    board.addEvent(g);
    LiveEvent g2 = g; g2.giftValue = 0; g2.giftCount = 3; // falls back to count
    board.addEvent(g2);
    LiveEvent other;
    other.type = EventType::Gift; other.userId = "u2"; other.username = "omar";
    other.giftValue = 100;
    board.addEvent(other);
    // A huge TEST gift must not pollute the real board.
    LiveEvent fake;
    fake.type = EventType::Gift; fake.source = EventSource::Test;
    fake.userId = "u3"; fake.username = "fake"; fake.giftValue = 99999;
    board.addEvent(fake);
    auto top = board.topGifters(10);
    CHECK(top.size() == 2);
    CHECK_EQ_STR(top[0].username, "omar");
    CHECK(top[0].score == 100);
    CHECK_EQ_STR(top[1].username, "sara");
    CHECK(top[1].score == 53);
    CHECK(board.topGifters(1).size() == 1);
    // Likes: likeCount, or 1 when absent.
    LiveEvent like;
    like.type = EventType::Like; like.userId = "u1"; like.username = "sara";
    like.likeCount = 7;
    board.addEvent(like);
    LiveEvent like2 = like; like2.likeCount = 0;
    board.addEvent(like2);
    auto likers = board.topLikers(5);
    CHECK(likers.size() == 1 && likers[0].score == 8);
    // Comments ignored.
    LiveEvent comment;
    comment.type = EventType::Comment; comment.userId = "u9"; comment.username = "x";
    board.addEvent(comment);
    CHECK(board.topGifters(10).size() == 2);
    // Tie-break by username.
    Leaderboard ties;
    for (const char* name : {"zoe", "amy"}) {
        LiveEvent e;
        e.type = EventType::Gift; e.userId = name; e.username = name; e.giftValue = 10;
        ties.addEvent(e);
    }
    CHECK_EQ_STR(ties.topGifters(2)[0].username, "amy");
    // Opt-in test inclusion.
    Leaderboard withTest(true);
    withTest.addEvent(fake);
    CHECK(withTest.topGifters(5).size() == 1);
    board.reset();
    CHECK(board.topGifters(5).empty() && board.topLikers(5).empty());
}

void testCapability() {
    auto caps = defaultCapabilities();
    CHECK(caps.size() == 10);
    std::map<std::string, Capability> byId;
    for (const auto& c : caps) byId[c.id] = c;
    CHECK(byId["tiktok_login_qr"].state == CapabilityState::NeedsSetup);
    CHECK_EQ_STR(byId["tiktok_login_qr"].reasonKey, "needs_auth_broker");
    CHECK(byId["native_partner_output"].state == CapabilityState::Unavailable);
    CHECK_EQ_STR(byId["native_partner_output"].reasonKey, "awaiting_tiktok_approval");
    CHECK(byId["virtual_camera"].state == CapabilityState::Unknown);
    CHECK(byId["community_events"].state == CapabilityState::Unavailable);
    CHECK_EQ_STR(byId["community_events"].reasonKey, "community_disabled");
    CHECK(byId["overlay_server"].state == CapabilityState::Available);
    CHECK_EQ_STR(capabilityStateName(CapabilityState::NeedsSetup), "needs_setup");
}

void testRtmp() {
    CHECK(validateRtmpUrl("rtmp://push.example.com/live").empty());
    CHECK(validateRtmpUrl("rtmps://push.example.com:1935/live").empty());
    CHECK(!validateRtmpUrl("").empty());
    CHECK(!validateRtmpUrl("http://push.example.com/live").empty());
    CHECK(!validateRtmpUrl("rtmp:///live").empty());
    CHECK(!validateRtmpUrl("rtmp://push.example.com/li ve").empty());
    CHECK(!validateRtmpUrl("rtmp://user:pass@push.example.com/live").empty());
    CHECK(!validateRtmpUrl("push.example.com/live").empty());
    CHECK(isValidStreamKey("live_abc123XYZ-_.~"));
    CHECK(!isValidStreamKey("short"));
    CHECK(!isValidStreamKey("has space in it ok"));
    CHECK(!isValidStreamKey(""));
    CHECK_EQ_STR(maskStreamKey("live_abc123XYZ"), "****");
    CHECK_EQ_STR(maskStreamKey(""), "");
}

void testPreflight() {
    CHECK(evaluatePathB(true, true, true, true).ready());
    auto b = evaluatePathB(true, false, true, false);
    CHECK(!b.ready());
    CHECK(b.checks.size() == 4);
    CHECK(b.checks[1].state == CapabilityState::NeedsSetup);
    CHECK_EQ_STR(b.checks[1].detailKey, "virtual_camera_not_installed");
    CHECK(evaluatePathC(true, true, true).ready());
    auto c = evaluatePathC(false, false, false);
    CHECK(!c.ready());
    CHECK(c.checks[2].state == CapabilityState::Unavailable);
    CHECK(!PreflightReport{}.ready());
}

void testPerformance() {
    PerfSample s;
    s.cpuPercent = 250; s.ramUsedMb = 99999; s.ramTotalMb = 8192;
    s.fps = -5; s.droppedFrames = -1; s.bitrateKbps = -100;
    auto v = validateSample(s);
    CHECK(v.cpuPercent == 100.0);
    CHECK(v.ramUsedMb == 8192.0);
    CHECK(v.fps == 0.0 && v.droppedFrames == 0 && v.bitrateKbps == 0);
    PerfHistory h(3);
    for (int i = 1; i <= 5; ++i) {
        PerfSample p; p.cpuPercent = i * 10; p.timestampMs = i;
        h.push(p);
    }
    CHECK(h.size() == 3);
    CHECK(h.latest()->cpuPercent == 50.0);
    CHECK(std::fabs(h.averageCpu() - 40.0) < 1e-9);
    CHECK(PerfHistory{}.averageCpu() == 0.0);
    CHECK(!PerfHistory{}.latest().has_value());
}

void testOverlay() {
    auto manifests = builtinManifests();
    CHECK(manifests.size() >= 8);
    std::set<std::string> ids;
    for (const auto& m : manifests) {
        CHECK(ids.insert(m.id).second); // unique
        CHECK(!m.nameKey.empty());
        CHECK(!m.minAppVersion.empty());
        auto json = manifestToJson(m);
        CHECK_EQ_STR(json.find("id")->asString(), m.id);
        CHECK(json.find("requiredEvents")->isArray());
    }
    CHECK(ids.count("recent-follower") && ids.count("top-gifters") &&
          ids.count("chat-box") && ids.count("event-feed"));
}

void testI18n() {
    CHECK(parseLanguage("ar") == Language::Arabic);
    CHECK(parseLanguage("en-US") == Language::English);
    CHECK(parseLanguage("fr") == Language::French);
    CHECK(parseLanguage("zz") == Language::Arabic);
    CHECK(isRtl(Language::Arabic));
    CHECK(!isRtl(Language::English));
    CHECK(!isRtl(Language::French));
    CHECK_EQ_STR(tr(Language::English, "dashboard"), "Dashboard");
    CHECK(tr(Language::Arabic, "dashboard") != "Dashboard");
    CHECK(!tr(Language::Arabic, "dashboard").empty());
    CHECK_EQ_STR(tr(Language::French, "settings"), "Paramètres");
    // Unknown key falls back to the key itself.
    CHECK_EQ_STR(tr(Language::Arabic, "no_such_key_xyz"), "no_such_key_xyz");
    auto keys = translationKeys();
    CHECK(keys.size() >= 55);
    // Every key has a real (non-key) translation in all three languages.
    for (const auto& k : keys) {
        CHECK(tr(Language::Arabic, k) != k);
        CHECK(tr(Language::English, k) != k);
        CHECK(tr(Language::French, k) != k);
    }
    CHECK_EQ_STR(languageCode(Language::French), "fr");
}

} // namespace

int main() {
    testJson();
    testEvents();
    testScenes();
    testSettings();
    testOutputPaths();
    testRedaction();
    testLogging();
    testAlerts();
    testLeaderboard();
    testCapability();
    testRtmp();
    testPreflight();
    testPerformance();
    testOverlay();
    testI18n();
    std::printf("%d checks, %d failures\n", dz::test::checks(), dz::test::failures());
    if (dz::test::failures() == 0) std::printf("ALL TESTS PASSED\n");
    return dz::test::failures() == 0 ? 0 : 1;
}
