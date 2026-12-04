#pragma once

#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <thread>

namespace audio_studio {

struct BusState {
    float gain;
    float final_gain;
    bool muted;
};

struct RtpcState {
    double value;
    double minimum;
    double maximum;
    double default_value;
};

// All calls (including destruction) belong to the creating control thread.
// The host must route UI/Agent commands to that thread; no audio callback calls.
class AudioAdapter final {
public:
    AudioAdapter();
    ~AudioAdapter() noexcept;
    AudioAdapter(const AudioAdapter&) = delete;
    AudioAdapter& operator=(const AudioAdapter&) = delete;
    AudioAdapter(AudioAdapter&&) = delete;
    AudioAdapter& operator=(AudioAdapter&&) = delete;

    bool initialize(const std::filesystem::path& asset_root,
                    const std::filesystem::path& config_file);
    bool update(double elapsed_ms);
    bool shutdown();
    bool ready() const;

    // Trusted, precompiled assets only. Loading is synchronous on the control thread.
    bool load_bank(const std::filesystem::path& filename);
    bool has_bank(const std::filesystem::path& filename) const;
    bool unload_bank(const std::filesystem::path& filename);
    // Nonzero token means the native event was accepted, not that audio was heard.
    std::uint64_t post_event(const std::string& name);
    bool event_running(std::uint64_t token) const;
    bool stop_event(std::uint64_t token);

    // Linear gain [0, 1]; master means the named root bus, not a second gain stage.
    bool set_bus_gain(const std::string& name, float gain);
    bool set_bus_mute(const std::string& name, bool muted);
    std::optional<BusState> get_bus_state(const std::string& name) const;
    // Native asset range, not normalized; smoothing remains in the SDK.
    bool set_rtpc(const std::string& name, double value);
    bool reset_rtpc(const std::string& name);
    std::optional<RtpcState> get_rtpc_state(const std::string& name) const;

private:
    struct EventState;
    std::unique_ptr<EventState> events_;
    std::uint64_t next_token_ = 1;
    std::filesystem::path asset_root_;
    bool on_owner_thread() const noexcept;
    bool release();
    const std::thread::id thread_ = std::this_thread::get_id();
    bool owns_ = false;
    bool memory_ = false;
    bool engine_ = false;
    bool filesystem_open_ = false;
    bool extensions_ = false;
    bool ready_ = false;
};

} // namespace audio_studio
