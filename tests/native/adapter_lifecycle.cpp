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
    return 0;
}
