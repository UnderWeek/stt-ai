#include <SDL.h>

#include "imgui.h"
#include "imgui_impl_sdl2.h"
#include "imgui_impl_opengl3.h"
#include "imgui_impl_opengl3_loader.h"
#include "imgui_stdlib.h"

#include "whisper.h"

#include <portaudio.h>

#include <vector>
#include <string>
#include <mutex>
#include <thread>
#include <atomic>
#include <cmath>
#include <algorithm>
#include <filesystem>
#include <cstring>

// ============================================================================
// Audio Capture
// ============================================================================

class AudioCapture {
public:
    static constexpr int SAMPLE_RATE = WHISPER_SAMPLE_RATE; // 16000
    static constexpr int FRAMES_PER_BUFFER = 1024;

    AudioCapture() {
        Pa_Initialize();
    }

    ~AudioCapture() {
        stop();
        Pa_Terminate();
    }

    bool start() {
        std::lock_guard<std::mutex> lock(mtx_);
        samples_.clear();
        peak_level_ = 0.0f;

        PaError err = Pa_OpenDefaultStream(
            &stream_, 1, 0, paFloat32,
            SAMPLE_RATE, FRAMES_PER_BUFFER,
            paCallback, this
        );
        if (err != paNoError) return false;

        err = Pa_StartStream(stream_);
        if (err != paNoError) {
            Pa_CloseStream(stream_);
            stream_ = nullptr;
            return false;
        }

        recording_ = true;
        return true;
    }

    void stop() {
        if (stream_) {
            recording_ = false;
            Pa_StopStream(stream_);
            Pa_CloseStream(stream_);
            stream_ = nullptr;
        }
    }

    bool isRecording() const { return recording_; }

    float getPeakLevel() const { return peak_level_.load(); }

    std::vector<float> getSamples() {
        std::lock_guard<std::mutex> lock(mtx_);
        return samples_;
    }

    float getDurationSeconds() {
        std::lock_guard<std::mutex> lock(mtx_);
        return static_cast<float>(samples_.size()) / SAMPLE_RATE;
    }

private:
    static int paCallback(
        const void* input, void* /*output*/,
        unsigned long frameCount,
        const PaStreamCallbackTimeInfo* /*timeInfo*/,
        PaStreamCallbackFlags /*flags*/,
        void* userData
    ) {
        auto* self = static_cast<AudioCapture*>(userData);
        const auto* in = static_cast<const float*>(input);

        std::lock_guard<std::mutex> lock(self->mtx_);
        float peak = 0.0f;
        for (unsigned long i = 0; i < frameCount; ++i) {
            self->samples_.push_back(in[i]);
            float abs_val = std::fabs(in[i]);
            if (abs_val > peak) peak = abs_val;
        }
        self->peak_level_ = peak;
        return paContinue;
    }

    PaStream* stream_ = nullptr;
    std::vector<float> samples_;
    std::mutex mtx_;
    std::atomic<bool> recording_{false};
    std::atomic<float> peak_level_{0.0f};
};

// ============================================================================
// Whisper Engine
// ============================================================================

class WhisperEngine {
public:
    bool load(const std::string& model_path) {
        whisper_context_params cparams = whisper_context_default_params();
        cparams.use_gpu = false;
        ctx_ = whisper_init_from_file_with_params(model_path.c_str(), cparams);
        return ctx_ != nullptr;
    }

    ~WhisperEngine() {
        if (ctx_) whisper_free(ctx_);
    }

    std::string transcribe(const std::vector<float>& samples, const std::string& lang) {
        if (!ctx_ || samples.empty()) return "";

        whisper_full_params wparams = whisper_full_default_params(WHISPER_SAMPLING_GREEDY);
        wparams.n_threads = std::max(1, static_cast<int>(std::thread::hardware_concurrency()) - 1);
        wparams.print_progress = false;
        wparams.print_special = false;
        wparams.print_realtime = false;
        wparams.print_timestamps = false;
        wparams.single_segment = false;
        wparams.no_timestamps = true;

        if (lang == "auto") {
            wparams.language = "auto";
            wparams.detect_language = true;
        } else {
            wparams.language = lang.c_str();
            wparams.detect_language = false;
        }
        wparams.translate = false;

        if (whisper_full(ctx_, wparams, samples.data(), static_cast<int>(samples.size())) != 0) {
            return "[error: transcription failed]";
        }

        std::string result;
        int n_segments = whisper_full_n_segments(ctx_);
        for (int i = 0; i < n_segments; ++i) {
            const char* text = whisper_full_get_segment_text(ctx_, i);
            if (text) result += text;
        }
        return result;
    }

    bool isLoaded() const { return ctx_ != nullptr; }

private:
    whisper_context* ctx_ = nullptr;
};

// ============================================================================
// UI Style
// ============================================================================

static void setupStyle() {
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* colors = style.Colors;

    // Dark modern theme
    colors[ImGuiCol_WindowBg]           = ImVec4(0.10f, 0.10f, 0.12f, 1.00f);
    colors[ImGuiCol_ChildBg]            = ImVec4(0.13f, 0.13f, 0.15f, 1.00f);
    colors[ImGuiCol_PopupBg]            = ImVec4(0.13f, 0.13f, 0.15f, 0.95f);
    colors[ImGuiCol_Border]             = ImVec4(0.25f, 0.25f, 0.30f, 0.50f);
    colors[ImGuiCol_FrameBg]            = ImVec4(0.15f, 0.15f, 0.18f, 1.00f);
    colors[ImGuiCol_FrameBgHovered]     = ImVec4(0.20f, 0.20f, 0.24f, 1.00f);
    colors[ImGuiCol_FrameBgActive]      = ImVec4(0.24f, 0.24f, 0.28f, 1.00f);
    colors[ImGuiCol_TitleBg]            = ImVec4(0.08f, 0.08f, 0.10f, 1.00f);
    colors[ImGuiCol_TitleBgActive]      = ImVec4(0.12f, 0.12f, 0.14f, 1.00f);
    colors[ImGuiCol_MenuBarBg]          = ImVec4(0.12f, 0.12f, 0.14f, 1.00f);
    colors[ImGuiCol_ScrollbarBg]        = ImVec4(0.10f, 0.10f, 0.12f, 1.00f);
    colors[ImGuiCol_ScrollbarGrab]      = ImVec4(0.30f, 0.30f, 0.35f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.40f, 0.40f, 0.45f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabActive]  = ImVec4(0.50f, 0.50f, 0.55f, 1.00f);
    colors[ImGuiCol_CheckMark]          = ImVec4(0.40f, 0.70f, 1.00f, 1.00f);
    colors[ImGuiCol_SliderGrab]         = ImVec4(0.40f, 0.70f, 1.00f, 1.00f);
    colors[ImGuiCol_SliderGrabActive]   = ImVec4(0.50f, 0.80f, 1.00f, 1.00f);
    colors[ImGuiCol_Button]             = ImVec4(0.20f, 0.40f, 0.70f, 1.00f);
    colors[ImGuiCol_ButtonHovered]      = ImVec4(0.25f, 0.50f, 0.80f, 1.00f);
    colors[ImGuiCol_ButtonActive]       = ImVec4(0.15f, 0.35f, 0.65f, 1.00f);
    colors[ImGuiCol_Header]             = ImVec4(0.20f, 0.40f, 0.70f, 0.50f);
    colors[ImGuiCol_HeaderHovered]      = ImVec4(0.25f, 0.50f, 0.80f, 0.60f);
    colors[ImGuiCol_HeaderActive]       = ImVec4(0.30f, 0.55f, 0.85f, 0.70f);
    colors[ImGuiCol_Separator]          = ImVec4(0.25f, 0.25f, 0.30f, 0.50f);
    colors[ImGuiCol_Tab]                = ImVec4(0.15f, 0.15f, 0.18f, 1.00f);
    colors[ImGuiCol_TabHovered]         = ImVec4(0.25f, 0.50f, 0.80f, 0.80f);
    colors[ImGuiCol_Text]               = ImVec4(0.90f, 0.90f, 0.93f, 1.00f);
    colors[ImGuiCol_TextDisabled]       = ImVec4(0.50f, 0.50f, 0.55f, 1.00f);

    style.WindowRounding    = 8.0f;
    style.ChildRounding     = 6.0f;
    style.FrameRounding     = 6.0f;
    style.PopupRounding     = 6.0f;
    style.ScrollbarRounding = 6.0f;
    style.GrabRounding      = 4.0f;
    style.TabRounding       = 6.0f;
    style.WindowPadding     = ImVec2(16, 16);
    style.FramePadding      = ImVec2(10, 6);
    style.ItemSpacing       = ImVec2(10, 8);
    style.ScrollbarSize     = 14.0f;
}

// ============================================================================
// Find model path relative to executable
// ============================================================================

static std::string findModelPath() {
    namespace fs = std::filesystem;

    // Try relative to executable
    std::error_code ec;
    auto exe_path = fs::read_symlink("/proc/self/exe", ec);
    if (!ec) {
        auto dir = exe_path.parent_path().parent_path(); // build/../
        auto model = dir / "models" / "ggml-base.bin";
        if (fs::exists(model)) return model.string();
    }

    // Try current directory
    if (fs::exists("models/ggml-base.bin")) return "models/ggml-base.bin";

    // Try common paths
    const char* home = std::getenv("HOME");
    if (home) {
        auto p = fs::path(home) / "sst-ai" / "models" / "ggml-base.bin";
        if (fs::exists(p)) return p.string();
    }

    return "models/ggml-base.bin";
}

// ============================================================================
// Main
// ============================================================================

int main(int /*argc*/, char** /*argv*/) {
    // Init SDL
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init error: %s\n", SDL_GetError());
        return 1;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

    SDL_Window* window = SDL_CreateWindow(
        "SST-AI | Speech to Text",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        900, 640,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI
    );
    if (!window) {
        fprintf(stderr, "SDL_CreateWindow error: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_GLContext gl_context = SDL_GL_CreateContext(window);
    SDL_GL_MakeCurrent(window, gl_context);
    SDL_GL_SetSwapInterval(1); // vsync

    // Init ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    // Load font - try to find a system font with Cyrillic support
    ImFont* font = nullptr;
    const char* font_paths[] = {
        "/usr/share/fonts/noto/NotoSans-Regular.ttf",
        "/usr/share/fonts/TTF/NotoSans-Regular.ttf",
        "/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf",
        "/usr/share/fonts/noto-cjk/NotoSansCJK-Regular.ttc",
        "/usr/share/fonts/TTF/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/liberation/LiberationSans-Regular.ttf",
        "/usr/share/fonts/TTF/LiberationSans-Regular.ttf",
    };

    for (const char* path : font_paths) {
        if (std::filesystem::exists(path)) {
            ImFontConfig config;
            config.OversampleH = 2;
            config.OversampleV = 2;

            // Build glyph ranges: Latin + Cyrillic
            static const ImWchar ranges[] = {
                0x0020, 0x00FF, // Basic Latin + Latin Supplement
                0x0400, 0x04FF, // Cyrillic
                0x2000, 0x206F, // General Punctuation
                0,
            };

            font = io.Fonts->AddFontFromFileTTF(path, 18.0f, &config, ranges);
            if (font) break;
        }
    }
    if (!font) {
        io.Fonts->AddFontDefault();
    }

    setupStyle();

    ImGui_ImplSDL2_InitForOpenGL(window, gl_context);
    ImGui_ImplOpenGL3_Init("#version 330");

    // Init Whisper
    WhisperEngine whisper;
    std::string model_path = findModelPath();
    bool model_loading = true;
    bool model_loaded = false;
    std::string model_error;

    // Load model in background thread
    std::thread model_thread([&]() {
        if (whisper.load(model_path)) {
            model_loaded = true;
        } else {
            model_error = "Failed to load model: " + model_path;
        }
        model_loading = false;
    });
    model_thread.detach();

    // App state
    AudioCapture audio;
    std::string transcribed_text;
    std::string status_text = "Loading model...";
    bool processing = false;
    int selected_lang = 0; // 0=ru, 1=en, 2=auto
    const char* lang_labels[] = { "Russian", "English", "Auto" };
    const char* lang_codes[]  = { "ru", "en", "auto" };

    // Level meter history
    std::vector<float> level_history(80, 0.0f);
    int level_idx = 0;

    // Main loop
    bool running = true;
    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL2_ProcessEvent(&event);
            if (event.type == SDL_QUIT) running = false;
            if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_CLOSE)
                running = false;
        }

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();

        // Update status
        if (model_loading) {
            status_text = "Loading model...";
        } else if (!model_loaded && !model_error.empty()) {
            status_text = model_error;
        } else if (processing) {
            status_text = "Transcribing...";
        } else if (audio.isRecording()) {
            char buf[64];
            snprintf(buf, sizeof(buf), "Recording... %.1fs", audio.getDurationSeconds());
            status_text = buf;
        } else if (model_loaded) {
            status_text = "Ready";
        }

        // Update level meter
        if (audio.isRecording()) {
            level_history[level_idx] = audio.getPeakLevel();
            level_idx = (level_idx + 1) % static_cast<int>(level_history.size());
        }

        // Full-window ImGui panel
        ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(viewport->WorkPos);
        ImGui::SetNextWindowSize(viewport->WorkSize);
        ImGui::Begin("##main", nullptr,
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
            ImGuiWindowFlags_NoBringToFrontOnFocus);

        // Title
        {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.40f, 0.70f, 1.00f, 1.00f));
            float title_size = 24.0f;
            ImGui::SetWindowFontScale(title_size / 18.0f);
            ImGui::Text("SST-AI");
            ImGui::SetWindowFontScale(1.0f);
            ImGui::PopStyleColor();
            ImGui::SameLine();
            ImGui::TextDisabled("Speech to Text");
        }
        ImGui::Separator();
        ImGui::Spacing();

        // Controls row
        {
            // Language selector
            ImGui::Text("Language:");
            ImGui::SameLine();
            ImGui::SetNextItemWidth(140);
            ImGui::Combo("##lang", &selected_lang, lang_labels, IM_ARRAYSIZE(lang_labels));

            ImGui::SameLine();
            ImGui::Dummy(ImVec2(20, 0));
            ImGui::SameLine();

            // Record button
            bool can_record = model_loaded && !processing;
            if (!can_record) ImGui::BeginDisabled();

            if (audio.isRecording()) {
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.70f, 0.20f, 0.20f, 1.00f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.80f, 0.25f, 0.25f, 1.00f));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.60f, 0.15f, 0.15f, 1.00f));
                if (ImGui::Button("  Stop  ", ImVec2(120, 36))) {
                    audio.stop();
                    // Start transcription in background
                    processing = true;
                    auto samples = audio.getSamples();
                    std::string lang = lang_codes[selected_lang];
                    std::thread([&whisper, &transcribed_text, &processing, &status_text,
                                 samples = std::move(samples), lang]() {
                        std::string result = whisper.transcribe(samples, lang);
                        transcribed_text += result + "\n";
                        processing = false;
                    }).detach();
                    // Reset level meter
                    std::fill(level_history.begin(), level_history.end(), 0.0f);
                }
                ImGui::PopStyleColor(3);
            } else {
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.20f, 0.55f, 0.20f, 1.00f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.25f, 0.65f, 0.25f, 1.00f));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.15f, 0.45f, 0.15f, 1.00f));
                if (ImGui::Button("  Record  ", ImVec2(120, 36))) {
                    audio.start();
                }
                ImGui::PopStyleColor(3);
            }

            if (!can_record) ImGui::EndDisabled();

            ImGui::SameLine();
            if (ImGui::Button("Clear", ImVec2(80, 36))) {
                transcribed_text.clear();
            }

            ImGui::SameLine();
            if (ImGui::Button("Copy", ImVec2(80, 36))) {
                SDL_SetClipboardText(transcribed_text.c_str());
            }
        }

        ImGui::Spacing();

        // Audio level meter
        {
            ImGui::Text("Audio Level:");
            float avail_w = ImGui::GetContentRegionAvail().x;

            // Draw waveform-style level meter
            ImDrawList* draw_list = ImGui::GetWindowDrawList();
            ImVec2 pos = ImGui::GetCursorScreenPos();
            float bar_h = 40.0f;

            draw_list->AddRectFilled(pos, ImVec2(pos.x + avail_w, pos.y + bar_h),
                IM_COL32(20, 20, 25, 255), 4.0f);

            int n = static_cast<int>(level_history.size());
            float bar_w = avail_w / n;
            for (int i = 0; i < n; ++i) {
                int idx = (level_idx + i) % n;
                float level = level_history[idx];
                float h = level * bar_h * 2.0f; // scale up
                h = std::min(h, bar_h);

                // Color gradient: green -> yellow -> red
                int r, g;
                if (level < 0.3f) {
                    r = static_cast<int>(level / 0.3f * 100);
                    g = 200;
                } else if (level < 0.7f) {
                    r = 200;
                    g = 200 - static_cast<int>((level - 0.3f) / 0.4f * 150);
                } else {
                    r = 230;
                    g = 50;
                }

                float x = pos.x + i * bar_w;
                float y_top = pos.y + bar_h - h;
                draw_list->AddRectFilled(
                    ImVec2(x + 1, y_top),
                    ImVec2(x + bar_w - 1, pos.y + bar_h),
                    IM_COL32(r, g, 60, 220), 2.0f
                );
            }
            ImGui::Dummy(ImVec2(avail_w, bar_h));
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        // Transcription output
        {
            ImGui::Text("Transcription:");
            float avail_h = ImGui::GetContentRegionAvail().y - 40.0f;
            ImGui::InputTextMultiline("##output", &transcribed_text,
                ImVec2(-1, avail_h),
                ImGuiInputTextFlags_ReadOnly);
        }

        // Status bar
        {
            ImGui::Separator();
            if (model_loading || processing) {
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.00f, 0.80f, 0.30f, 1.00f));
            } else if (!model_error.empty() && !model_loaded) {
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.00f, 0.30f, 0.30f, 1.00f));
            } else {
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.50f, 0.80f, 0.50f, 1.00f));
            }
            ImGui::Text("Status: %s", status_text.c_str());
            ImGui::PopStyleColor();
        }

        ImGui::End();

        // Render
        ImGui::Render();
        int display_w, display_h;
        SDL_GL_GetDrawableSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(0.10f, 0.10f, 0.12f, 1.00f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        SDL_GL_SwapWindow(window);
    }

    // Cleanup
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
    SDL_GL_DeleteContext(gl_context);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
