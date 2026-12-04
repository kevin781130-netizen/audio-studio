#include "audio_adapter.h"

#include <SparkyStudios/Audio/Amplitude/Amplitude.h>
#include <SparkyStudios/Audio/Amplitude/IO/DiskFileSystem.h>

#include <atomic>
#include <cmath>
#include <exception>
#include <memory>
#include <map>
#include <chrono>
#include <limits>
#include <thread>

namespace audio_studio {
namespace am = SparkyStudios::Audio::Amplitude;
namespace {
std::atomic_flag claimed = ATOMIC_FLAG_INIT;
bool bank_filename(const std::filesystem::path& p) {
    return !p.empty() && !p.has_parent_path() && !p.has_root_path() && p.extension() == ".ambank";
}
}

struct AudioAdapter::EventState {
    std::map<std::uint64_t, am::EventCanceler> active;
};

AudioAdapter::AudioAdapter() = default;

bool AudioAdapter::on_owner_thread() const noexcept {
    return std::this_thread::get_id() == thread_;
}

AudioAdapter::~AudioAdapter() noexcept {
    if (!on_owner_thread()) std::terminate();
    try {
        if (!release()) std::terminate();
    } catch (...) {
        std::terminate();
    }
}

bool AudioAdapter::initialize(const std::filesystem::path& asset_root,
                              const std::filesystem::path& config_file) {
    if (!on_owner_thread() || owns_) return false;
    // DiskFileSystem resolves the compiled config relative to the asset root.
    if (config_file.empty() || config_file.has_parent_path() ||
        config_file.has_root_path() || config_file.extension() != ".amconfig") return false;
    std::error_code ec;
    if (!std::filesystem::is_regular_file(asset_root / config_file, ec) || ec) return false;
    if (claimed.test_and_set(std::memory_order_acquire)) return false;
    owns_ = true;
    try {
        // Refuse to take ownership of an externally initialized SDK.
        if (am::MemoryManager::IsInitialized()) {
            release();
            return false;
        }
        am::MemoryManager::Initialize();
        memory_ = true;
        auto* engine = am::Engine::GetInstance();
        if (!engine) {
            release();
            return false;
        }
        engine_ = true;
        auto fs = std::make_shared<am::DiskFileSystem>();
        fs->SetBasePath(std::filesystem::absolute(asset_root).native());
        engine->SetFileSystem(fs);
        engine->StartOpenFileSystem();
        filesystem_open_ = true;
        if (!engine->TryFinalizeOpenFileSystem()) {
            release();
            return false;
        }
        // The pinned DiskFileSystem has synchronous open/close.
        extensions_ = true;
        if (!am::Engine::RegisterDefaultExtensions() ||
            !engine->Initialize(config_file.native())) {
            release();
            return false;
        }
        asset_root_ = std::filesystem::absolute(asset_root);
        events_ = std::make_unique<EventState>();
        ready_ = true;
        return true;
    } catch (...) {
        release();
        throw;
    }
}

bool AudioAdapter::ready() const {
    return on_owner_thread() && ready_;
}

bool AudioAdapter::update(double elapsed_ms) {
    if (!ready() || !std::isfinite(elapsed_ms) || elapsed_ms < 0) return false;
    am::Engine::GetInstance()->AdvanceFrame(elapsed_ms);
    std::erase_if(events_->active, [](const auto& entry) { return !entry.second.Valid(); });
    return true;
}

bool AudioAdapter::has_bank(const std::filesystem::path& filename) const {
    return ready() && bank_filename(filename) &&
           am::Engine::GetInstance()->HasLoadedSoundBank(filename.native());
}

bool AudioAdapter::load_bank(const std::filesystem::path& filename) {
    if (!ready() || !bank_filename(filename) || has_bank(filename)) return false;
    std::error_code ec;
    if (!std::filesystem::is_regular_file(asset_root_ / "soundbanks" / filename, ec) || ec) return false;
    auto* engine = am::Engine::GetInstance();
    if (!engine->LoadSoundBank(filename.native())) return false;
    engine->StartLoadSoundFiles();
    // The SDK owns the loader threads. Do not unload or destroy while tasks run.
    while (!engine->TryFinalizeLoadSoundFiles())
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    return engine->HasLoadedSoundBank(filename.native());
}

bool AudioAdapter::unload_bank(const std::filesystem::path& filename) {
    if (!has_bank(filename)) return false;
    // Conservative across all banks: no asset unload while any event is running.
    std::erase_if(events_->active, [](const auto& entry) { return !entry.second.Valid(); });
    if (!events_->active.empty()) return false;
    auto* engine = am::Engine::GetInstance();
    // Drop residual completed/cancelled native event instances before bank assets.
    engine->CancelAllEvents();
    engine->AdvanceFrame(0);
    engine->UnloadSoundBank(filename.native());
    return !engine->HasLoadedSoundBank(filename.native());
}

std::uint64_t AudioAdapter::post_event(const std::string& name) {
    if (!ready() || name.empty()) return 0;
    auto* engine = am::Engine::GetInstance();
    const auto handle = engine->GetEventHandle(name);
    if (!handle) return 0;
    std::erase_if(events_->active, [](const auto& entry) { return !entry.second.Valid(); });
    if (events_->active.size() >= 256 || next_token_ == std::numeric_limits<std::uint64_t>::max()) return 0;
    // A single persistent preview entity, owned by this engine session.
    const auto entity = engine->AddEntity(1);
    if (!entity.Valid()) return 0;
    const auto token = next_token_++;
    auto [it, inserted] = events_->active.try_emplace(token);
    if (!inserted) return 0;
    try {
        it->second = engine->Trigger(handle, entity);
    } catch (...) {
        events_->active.erase(it);
        throw;
    }
    if (!it->second.Valid()) {
        events_->active.erase(it);
        return 0;
    }
    return token;
}

bool AudioAdapter::event_running(std::uint64_t token) const {
    if (!ready() || token == 0) return false;
    const auto it = events_->active.find(token);
    return it != events_->active.end() && it->second.Valid();
}

bool AudioAdapter::stop_event(std::uint64_t token) {
    if (!event_running(token)) return false;
    auto it = events_->active.find(token);
    it->second.Cancel();
    events_->active.erase(it);
    return true;
}

bool AudioAdapter::set_bus_gain(const std::string& name, float gain) {
    if (!ready() || name.empty() || !std::isfinite(gain) || gain < 0.0f || gain > 1.0f)
        return false;
    const auto bus = am::Engine::GetInstance()->FindBus(name);
    if (!bus.Valid()) return false;
    // Trusted compiled bus definitions must specify a registered fader.
    bus.SetGain(gain);
    return true;
}

bool AudioAdapter::set_bus_mute(const std::string& name, bool muted) {
    if (!ready() || name.empty()) return false;
    const auto bus = am::Engine::GetInstance()->FindBus(name);
    if (!bus.Valid()) return false;
    bus.SetMute(muted);
    return true;
}

std::optional<BusState> AudioAdapter::get_bus_state(const std::string& name) const {
    if (!ready() || name.empty()) return std::nullopt;
    const auto bus = am::Engine::GetInstance()->FindBus(name);
    if (!bus.Valid()) return std::nullopt;
    return BusState{bus.GetGain(), bus.GetFinalGain(), bus.IsMuted()};
}

bool AudioAdapter::set_rtpc(const std::string& name, double value) {
    if (!ready() || name.empty() || !std::isfinite(value)) return false;
    auto* engine = am::Engine::GetInstance();
    const auto rtpc = engine->GetRtpcHandle(name);
    if (!rtpc || value < rtpc->GetMinValue() || value > rtpc->GetMaxValue()) return false;
    engine->SetRtpcValue(rtpc, value);
    return true;
}

bool AudioAdapter::reset_rtpc(const std::string& name) {
    if (!ready() || name.empty()) return false;
    const auto rtpc = am::Engine::GetInstance()->GetRtpcHandle(name);
    if (!rtpc) return false;
    rtpc->Reset();
    return true;
}

std::optional<RtpcState> AudioAdapter::get_rtpc_state(const std::string& name) const {
    if (!ready() || name.empty()) return std::nullopt;
    const auto rtpc = am::Engine::GetInstance()->GetRtpcHandle(name);
    if (!rtpc) return std::nullopt;
    return RtpcState{rtpc->GetValue(), rtpc->GetMinValue(), rtpc->GetMaxValue(),
                     rtpc->GetDefaultValue()};
}

bool AudioAdapter::shutdown() {
    return on_owner_thread() && release();
}

bool AudioAdapter::release() {
    if (!owns_) return true;
    ready_ = false;
    if (engine_) {
        auto* engine = am::Engine::GetInstance();
        if (events_) {
            if (engine->IsInitialized()) engine->CancelAllEvents();
            events_.reset(); // release native handles before the SDK allocator
        }
        if (!engine->Deinitialize()) return false;
        if (filesystem_open_) {
            engine->StartCloseFileSystem();
            if (!engine->TryFinalizeCloseFileSystem()) return false;
            filesystem_open_ = false;
        }
        if (extensions_) {
            if (!am::Engine::UnregisterDefaultExtensions()) return false;
            extensions_ = false;
        }
        am::Engine::DestroyInstance();
        engine_ = false;
    }
    if (memory_) {
        am::MemoryManager::Deinitialize();
        memory_ = false;
    }
    owns_ = false;
    claimed.clear(std::memory_order_release);
    return true;
}

} // namespace audio_studio
