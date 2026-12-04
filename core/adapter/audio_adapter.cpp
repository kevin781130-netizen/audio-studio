#include "audio_adapter.h"

#include <SparkyStudios/Audio/Amplitude/Amplitude.h>
#include <SparkyStudios/Audio/Amplitude/IO/DiskFileSystem.h>

#include <atomic>
#include <cmath>
#include <exception>
#include <memory>

namespace audio_studio {
namespace am = SparkyStudios::Audio::Amplitude;
namespace {
std::atomic_flag claimed = ATOMIC_FLAG_INIT;
}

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
    return true;
}

bool AudioAdapter::shutdown() {
    return on_owner_thread() && release();
}

bool AudioAdapter::release() {
    if (!owns_) return true;
    ready_ = false;
    if (engine_) {
        auto* engine = am::Engine::GetInstance();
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
