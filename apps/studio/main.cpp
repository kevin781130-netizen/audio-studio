#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <imgui.h>
#include <backends/imgui_impl_sdl3.h>
#include <backends/imgui_impl_sdlrenderer3.h>
#include <array>
#include <cstdio>
#include <cstring>
#include <string>

namespace {
struct BusPreview { const char* name; float gain; bool muted; };
struct StudioState {
    int selected_event = 0;
    int selected_asset = 0;
    float rtpc_preview = 0.35f;
    bool show_project = true, show_events = true, show_mixer = true, show_inspector = true;
    std::string notice = "UI preview only — Audio Adapter is not connected.";
    std::array<BusPreview, 5> buses{{
        {"Master", 1.0f, false}, {"Music", 0.80f, false}, {"SFX", 0.90f, false},
        {"Voice", 1.0f, false}, {"Ambience", 0.65f, false}
    }};
};
constexpr std::array<const char*, 6> kEvents{{
    "player.footstep", "player.jump", "weapon.fire", "weapon.reload",
    "environment.wind", "ui.confirm"
}};
constexpr std::array<const char*, 4> kBanks{{
    "core.ambank", "player.ambank", "weapons.ambank", "environment.ambank"
}};

void draw_toolbar(const StudioState& state) {
    if (!ImGui::Begin("Toolbar")) { ImGui::End(); return; }
    ImGui::TextUnformatted("AUDIO STUDIO");
    ImGui::SameLine(); ImGui::TextDisabled("| Project: Demo");
    ImGui::SameLine(); ImGui::TextDisabled("| Runtime: disconnected");
    ImGui::SameLine(); ImGui::TextDisabled("| %s", state.notice.c_str());
    ImGui::End();
}
void draw_project(StudioState& state) {
    if (!state.show_project) return;
    if (!ImGui::Begin("Project Explorer", &state.show_project)) { ImGui::End(); return; }
    if (ImGui::TreeNodeEx("Project", ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_Leaf)) {
        ImGui::TextDisabled("Demo Project"); ImGui::TreePop();
    }
    if (ImGui::TreeNodeEx("Sound Banks", ImGuiTreeNodeFlags_DefaultOpen)) {
        for (int i=0; i<static_cast<int>(kBanks.size()); ++i)
            if (ImGui::Selectable(kBanks[static_cast<size_t>(i)], state.selected_asset==i)) state.selected_asset=i;
        ImGui::TreePop();
    }
    if (ImGui::TreeNodeEx("Events", ImGuiTreeNodeFlags_DefaultOpen)) {
        for (int i=0; i<static_cast<int>(kEvents.size()); ++i)
            if (ImGui::Selectable(kEvents[static_cast<size_t>(i)], state.selected_event==i)) state.selected_event=i;
        ImGui::TreePop();
    }
    ImGui::TextDisabled("RTPC | 5 preview parameters");
    ImGui::End();
}
void draw_events(StudioState& state) {
    if (!state.show_events) return;
    if (!ImGui::Begin("Event Editor", &state.show_events)) { ImGui::End(); return; }
    ImGui::Text("Selected Event: %s", kEvents[static_cast<size_t>(state.selected_event)]);
    ImGui::Separator();
    if (ImGui::BeginTable("event_table", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV |
                          ImGuiTableFlags_Resizable | ImGuiTableFlags_SizingStretchProp)) {
        ImGui::TableSetupColumn("Event");
        ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthFixed, 90.0f);
        ImGui::TableSetupColumn("Action", ImGuiTableColumnFlags_WidthFixed, 90.0f);
        ImGui::TableHeadersRow();
        for (int i=0; i<static_cast<int>(kEvents.size()); ++i) {
            ImGui::TableNextRow(); ImGui::TableSetColumnIndex(0);
            if (ImGui::Selectable(kEvents[static_cast<size_t>(i)], state.selected_event==i,
                                  ImGuiSelectableFlags_SpanAllColumns)) state.selected_event=i;
            ImGui::TableSetColumnIndex(1); ImGui::TextDisabled("Event");
            ImGui::TableSetColumnIndex(2);
            if (ImGui::SmallButton(("Select##"+std::to_string(i)).c_str())) state.selected_event=i;
        }
        ImGui::EndTable();
    }
    ImGui::Separator();
    ImGui::TextDisabled("Native playback becomes available after Audio Adapter integration.");
    if (ImGui::Button("Test Event")) state.notice="Playback unavailable: runtime is not connected.";
    ImGui::SameLine(); ImGui::TextDisabled("No audio will be emitted in this UI milestone.");
    ImGui::End();
}
void draw_mixer(StudioState& state) {
    if (!state.show_mixer) return;
    if (!ImGui::Begin("Mixer", &state.show_mixer)) { ImGui::End(); return; }
    ImGui::TextDisabled("Local preview controls — not connected to Amplitude.");
    ImGui::Separator();
    if (ImGui::BeginTable("mixer_table", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV |
                          ImGuiTableFlags_SizingStretchProp)) {
        ImGui::TableSetupColumn("Bus", ImGuiTableColumnFlags_WidthFixed, 100.0f);
        ImGui::TableSetupColumn("Gain", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Mute", ImGuiTableColumnFlags_WidthFixed, 60.0f);
        ImGui::TableHeadersRow();
        for (size_t i=0; i<state.buses.size(); ++i) {
            auto& bus=state.buses[i]; ImGui::PushID(static_cast<int>(i)); ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0); ImGui::TextUnformatted(bus.name);
            ImGui::TableSetColumnIndex(1); ImGui::SetNextItemWidth(-1.0f);
            ImGui::SliderFloat("##gain",&bus.gain,0.0f,1.0f,"%.2f");
            ImGui::TableSetColumnIndex(2); ImGui::Checkbox("##mute",&bus.muted);
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    ImGui::End();
}
void draw_inspector(StudioState& state) {
    if (!state.show_inspector) return;
    if (!ImGui::Begin("Inspector",&state.show_inspector)) { ImGui::End(); return; }
    ImGui::TextUnformatted("Event Properties"); ImGui::Separator();
    ImGui::Text("Name: %s",kEvents[static_cast<size_t>(state.selected_event)]);
    ImGui::TextDisabled("Kind: Event");
    ImGui::TextDisabled("Bank: %s",kBanks[static_cast<size_t>(state.selected_asset)]);
    ImGui::Spacing(); ImGui::TextUnformatted("RTPC Preview");
    ImGui::TextDisabled("player_speed (local only)");
    ImGui::SetNextItemWidth(-1.0f); ImGui::SliderFloat("##rtpc",&state.rtpc_preview,0.0f,1.0f,"%.2f");
    if (ImGui::Button("Reset Preview")) {
        state.rtpc_preview=0.35f; state.notice="RTPC preview reset; native engine unchanged.";
    }
    ImGui::Separator(); ImGui::TextDisabled("Values are UI-only until the adapter bridge is implemented.");
    ImGui::End();
}
void draw_status_bar() {
    if (ImGui::Begin("Status"))
        ImGui::TextDisabled("READY | GUI shell | SDL3 video/input | ImGui docking | Audio: disconnected");
    ImGui::End();
}
void draw_frame(StudioState& state) {
    ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport());
    draw_toolbar(state); draw_project(state); draw_events(state); draw_mixer(state); draw_inspector(state); draw_status_bar();
}
int run(bool self_test) {
    SDL_SetMainReady();
    if (!SDL_Init(SDL_INIT_VIDEO)) { std::fprintf(stderr,"SDL_Init failed: %s\n",SDL_GetError()); return 10; }
    const SDL_WindowFlags flags=SDL_WINDOW_RESIZABLE | (self_test ? SDL_WINDOW_HIDDEN : 0);
    SDL_Window* window=SDL_CreateWindow("Audio Studio",1440,900,flags);
    if (!window) { std::fprintf(stderr,"SDL_CreateWindow failed: %s\n",SDL_GetError()); SDL_Quit(); return 11; }
    SDL_Renderer* renderer=SDL_CreateRenderer(window,nullptr);
    if (!renderer) { std::fprintf(stderr,"SDL_CreateRenderer failed: %s\n",SDL_GetError()); SDL_DestroyWindow(window); SDL_Quit(); return 12; }
    IMGUI_CHECKVERSION(); ImGui::CreateContext();
    ImGuiIO& io=ImGui::GetIO(); io.ConfigFlags|=ImGuiConfigFlags_DockingEnable; io.IniFilename=nullptr;
    ImGui::StyleColorsDark();
    if (!ImGui_ImplSDL3_InitForSDLRenderer(window,renderer)) {
        std::fprintf(stderr,"ImGui SDL3 platform backend init failed.\n");
        ImGui::DestroyContext(); SDL_DestroyRenderer(renderer); SDL_DestroyWindow(window); SDL_Quit(); return 13;
    }
    if (!ImGui_ImplSDLRenderer3_Init(renderer)) {
        std::fprintf(stderr,"ImGui SDL renderer backend init failed.\n");
        ImGui_ImplSDL3_Shutdown(); ImGui::DestroyContext(); SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window); SDL_Quit(); return 14;
    }
    StudioState state; bool running=true; int frames=0;
    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL3_ProcessEvent(&event);
            if (event.type==SDL_EVENT_QUIT ||
                (event.type==SDL_EVENT_WINDOW_CLOSE_REQUESTED && event.window.windowID==SDL_GetWindowID(window)))
                running=false;
        }
        ImGui_ImplSDLRenderer3_NewFrame(); ImGui_ImplSDL3_NewFrame(); ImGui::NewFrame();
        draw_frame(state); ImGui::Render();
        SDL_SetRenderDrawColor(renderer,20,23,29,255); SDL_RenderClear(renderer);
        ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(),renderer); SDL_RenderPresent(renderer);
        if (self_test && ++frames>=2) running=false;
    }
    ImGui_ImplSDLRenderer3_Shutdown(); ImGui_ImplSDL3_Shutdown(); ImGui::DestroyContext();
    SDL_DestroyRenderer(renderer); SDL_DestroyWindow(window); SDL_Quit();
    if (self_test) std::puts("AUDIO_STUDIO_GUI_SMOKE_PASS");
    return 0;
}
} // namespace
int main(int argc,char** argv) {
    const bool self_test=argc==2 && std::strcmp(argv[1],"--self-test")==0;
    return run(self_test);
}
