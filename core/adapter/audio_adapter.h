#pragma once

#include <filesystem>
#include <thread>

namespace audio_studio {

// All calls (including destruction) belong to the creating control thread.
// The host must route UI/Agent commands to that thread; no audio callback calls.
class AudioAdapter final {
public:
    AudioAdapter() = default;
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

private:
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
