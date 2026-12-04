#include "audio_adapter.h"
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
    return 0;
}
