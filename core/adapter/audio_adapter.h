#pragma once

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <thread>

namespace audio_studio {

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
