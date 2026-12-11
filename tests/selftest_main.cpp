// SPDX-License-Identifier: GPL-2.0-or-later
// Headless self-test subset: prints PASS/FAIL lines, exit 0 on success.
// Used as the dz_selftest binary; mirrors the app's --self-test concept.
#include "dz/events.hpp"
#include "dz/i18n.hpp"
#include "dz/json.hpp"
#include "dz/leaderboard.hpp"
#include "dz/output_paths.hpp"
#include "dz/redaction.hpp"
#include "dz/scenes.hpp"
#include "dz/settings.hpp"
#include <cstdio>
#include <string>

using namespace dz::core;

namespace {
int failures = 0;
void check(const char* name, bool ok) {
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", name);
    if (!ok) ++failures;
}
} // namespace

int main() {
    auto json = parse(R"({"a":[1,2,3],"b":"x"})");
    check("json_parse", json.has_value() && json->find("a")->asArray().size() == 3);
    check("json_roundtrip", json && parse(json->stringify()) == json);

    AppSettings settings;
    check("settings_defaults_valid", settings.validate().empty());
    check("settings_roundtrip",
          settingsFromJson(toJson(settings)).canvasHeight == 1920);

    SceneCollection scenes;
    Scene main; main.id = "main"; main.name = "Main";
    scenes.addScene(main);
    auto restored = sceneCollectionFromJson(*parse(toJson(scenes).stringify()));
    check("scenes_roundtrip", restored.scenes.size() == 1);

    LiveEvent gift;
    gift.type = EventType::Gift; gift.username = "sara"; gift.giftValue = 10;
    Leaderboard board;
    board.addEvent(gift);
    LiveEvent fake = gift; fake.source = EventSource::Test; fake.giftValue = 9999;
    board.addEvent(fake);
    check("leaderboard_excludes_test",
          board.topGifters(1).size() == 1 && board.topGifters(1)[0].score == 10);

    OutputInputs inputs;
    inputs.engineAvailable = true;
    auto rec = recommendPath(assessPaths(inputs));
    check("output_recommends_local", rec.has_value() && *rec == OutputPath::LocalD);
    check("output_a_unavailable_without_approval",
          assessPaths(inputs)[0].state == PathState::Unavailable);

    std::string redacted = redactSecrets("stream_key=live_secretvalue123");
    check("redaction_masks_stream_key",
          redacted.find("live_secretvalue123") == std::string::npos);

    check("i18n_arabic_rtl", isRtl(Language::Arabic) &&
                                 tr(Language::Arabic, "dashboard") != "dashboard");

    std::printf(failures == 0 ? "SELFTEST OK\n" : "SELFTEST FAILED (%d)\n", failures);
    return failures == 0 ? 0 : 1;
}
