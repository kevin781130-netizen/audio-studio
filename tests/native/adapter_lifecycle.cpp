#include "audio_adapter.h"
#include <SparkyStudios/Audio/Amplitude/Amplitude.h>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <limits>
#include <thread>

#define REQUIRE(expr) do { if (!(expr)) { std::cerr << "FAIL: " #expr << '\n'; return 1; } } while (false)

int main(int argc, char** argv) {
    REQUIRE(argc == 2);
    const std::filesystem::path assets = argv[1];
    audio_studio::AudioAdapter first, second;
    REQUIRE(!first.ready());
    REQUIRE(!first.update(16.0));
    REQUIRE(!first.initialize(assets, "missing.amconfig"));
    REQUIRE(first.initialize(assets, "tests.config.amconfig"));
    REQUIRE(first.ready());
    REQUIRE(!first.initialize(assets, "tests.config.amconfig"));
    REQUIRE(!second.initialize(assets, "tests.config.amconfig"));
    REQUIRE(first.update(16.0));
    REQUIRE(!first.update(-1.0));
    REQUIRE(!first.update(std::numeric_limits<double>::quiet_NaN()));
    bool other_rejected = false;
    std::thread other([&] {
        other_rejected = !first.ready() && !first.update(16.0) && !first.shutdown();
    });
    other.join();
    REQUIRE(other_rejected);
    REQUIRE(first.ready());
    REQUIRE(first.shutdown());
    REQUIRE(first.shutdown());
    REQUIRE(!first.ready());
    REQUIRE(second.initialize(assets, "tests.config.amconfig"));
    REQUIRE(second.update(16.0));
    REQUIRE(second.shutdown());
    REQUIRE(first.initialize(assets, "tests.config.amconfig"));
    REQUIRE(first.shutdown());
    std::cout << "ADAPTER_LIFECYCLE_PASS (null driver)\n";

    REQUIRE(!first.load_bank("tests.init.ambank"));
    REQUIRE(first.post_event("mute_bg_bus") == 0);
    REQUIRE(first.initialize(assets, "tests.config.amconfig"));
    REQUIRE(!first.load_bank("../tests.init.ambank"));
    REQUIRE(!first.load_bank("missing.ambank"));
    REQUIRE(first.load_bank("tests.init.ambank"));
    REQUIRE(first.has_bank("tests.init.ambank"));
    REQUIRE(!first.load_bank("tests.init.ambank"));
    REQUIRE(first.post_event("no_such_event") == 0);
    // Assert an actual native side effect, not merely a nonzero token.
    namespace am = SparkyStudios::Audio::Amplitude;
    {
        auto bus = am::Engine::GetInstance()->FindBus("environment");
        REQUIRE(bus.Valid());
        REQUIRE(!bus.IsMuted());
        const auto token = first.post_event("mute_bg_bus");
        REQUIRE(token != 0);
        REQUIRE(first.event_running(token));
        REQUIRE(bus.IsMuted());
        REQUIRE(!first.unload_bank("tests.init.ambank"));
        REQUIRE(first.stop_event(token));
        REQUIRE(!first.event_running(token));
        REQUIRE(!first.stop_event(token));
    }
    REQUIRE(first.update(16.0));
    REQUIRE(first.unload_bank("tests.init.ambank"));
    REQUIRE(!first.has_bank("tests.init.ambank"));
    REQUIRE(!first.unload_bank("tests.init.ambank"));
    REQUIRE(first.post_event("mute_bg_bus") == 0);
    REQUIRE(first.load_bank("tests.init.ambank"));
    const auto live = first.post_event("stop_throw");
    REQUIRE(live != 0);
    REQUIRE(first.shutdown());
    REQUIRE(!first.event_running(live));
    REQUIRE(first.initialize(assets, "tests.config.amconfig"));
    REQUIRE(first.load_bank("tests.init.ambank"));
    const auto next = first.post_event("mute_bg_bus");
    REQUIRE(next != 0 && next != live);
    REQUIRE(!first.stop_event(live));
    REQUIRE(first.update(16.0));
    REQUIRE(!first.event_running(next));
    REQUIRE(first.unload_bank("tests.init.ambank"));
    REQUIRE(first.shutdown());
    std::cout << "ADAPTER_BANK_EVENT_PASS (null driver)\n";

    REQUIRE(!first.get_bus_state("master"));
    REQUIRE(!first.set_bus_gain("master", 0.5f));
    REQUIRE(!first.get_rtpc_state("rtpc_player_height"));
    REQUIRE(first.initialize(assets, "tests.config.amconfig"));
    REQUIRE(!first.get_bus_state("missing"));
    REQUIRE(!first.set_bus_mute("missing", true));
    REQUIRE(!first.set_bus_gain("master", -0.1f));
    REQUIRE(!first.set_bus_gain("master", 1.1f));
    REQUIRE(!first.set_bus_gain("master", std::numeric_limits<float>::quiet_NaN()));
    REQUIRE(first.set_bus_gain("master", 0.5f));
    REQUIRE(first.set_bus_gain("environment", 0.5f));
    REQUIRE(first.update(16.0));
    {
        const auto native = am::Engine::GetInstance()->FindBus("environment");
        const auto state = first.get_bus_state("environment");
        REQUIRE(native.Valid() && state.has_value());
        REQUIRE(std::abs(native.GetGain() - 0.5f) < 0.0001f);
        REQUIRE(std::abs(state->gain - 0.5f) < 0.0001f);
        // Authored gain 0.25 * parent gain 0.5 * user gain 0.5.
        REQUIRE(std::abs(state->final_gain - 0.0625f) < 0.0001f);
        REQUIRE(first.set_bus_mute("environment", true));
        REQUIRE(native.IsMuted());
        REQUIRE(first.get_bus_state("environment")->muted);
        REQUIRE(first.get_bus_state("environment")->final_gain == 0.0f);
        REQUIRE(first.set_bus_mute("environment", false));
        REQUIRE(!native.IsMuted());
    }
    REQUIRE(!first.set_rtpc("rtpc_player_height", 50.0));
    REQUIRE(first.load_bank("tests.init.ambank"));
    REQUIRE(!first.get_rtpc_state("missing"));
    REQUIRE(!first.reset_rtpc("missing"));
    REQUIRE(!first.set_rtpc("rtpc_player_height", -1.0));
    REQUIRE(!first.set_rtpc("rtpc_player_height", 101.0));
    REQUIRE(!first.set_rtpc("rtpc_player_height", std::numeric_limits<double>::infinity()));
    REQUIRE(first.set_rtpc("rtpc_player_height", 42.0));
    {
        const auto native = am::Engine::GetInstance()->GetRtpcHandle("rtpc_player_height");
        const auto state = first.get_rtpc_state("rtpc_player_height");
        REQUIRE(native && state.has_value());
        REQUIRE(native->GetValue() == 42.0 && state->value == 42.0);
        REQUIRE(state->minimum == 0.0 && state->maximum == 100.0 && state->default_value == 0.0);
        REQUIRE(first.reset_rtpc("rtpc_player_height"));
        REQUIRE(native->GetValue() == 0.0);
    }
    REQUIRE(first.set_rtpc("wind_force", 100.0));
    REQUIRE(first.get_rtpc_state("wind_force")->value == 0.0);
    for (int i = 0; i < 5; ++i) REQUIRE(first.update(100.0));
    const auto intermediate = first.get_rtpc_state("wind_force")->value;
    REQUIRE(intermediate > 0.0 && intermediate < 100.0);
    for (int i = 0; i < 7; ++i) REQUIRE(first.update(100.0));
    REQUIRE(std::abs(first.get_rtpc_state("wind_force")->value - 100.0) < 0.001);
    bool mixer_thread_rejected = false;
    std::thread mixer_other([&] {
        mixer_thread_rejected = !first.set_bus_gain("master", 0.1f) &&
            !first.get_bus_state("master") && !first.set_bus_mute("master", true) &&
            !first.set_rtpc("wind_force", 0.0) && !first.get_rtpc_state("wind_force") &&
            !first.reset_rtpc("wind_force");
    });
    mixer_other.join();
    REQUIRE(mixer_thread_rejected);
    REQUIRE(first.unload_bank("tests.init.ambank"));
    REQUIRE(!first.get_rtpc_state("wind_force"));
    REQUIRE(!first.set_rtpc("wind_force", 1.0));
    REQUIRE(first.shutdown());
    REQUIRE(!first.get_bus_state("master"));
    std::cout << "ADAPTER_MIXER_RTPC_PASS (null driver)\n";
    return 0;
}
