// Window, input and main loop. The game sleeps until something happens: it only
// draws when the picture changes, so it uses almost no CPU while you think.
#include "app.hpp"
#include "RmlUi_Platform_SDL.h"
#include "RmlUi_Renderer_GL3.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <cstdlib>
#include <cstring>
#include <vector>
#ifdef SYL_DEV
#include "dev.hpp"
#endif

struct Asset { const char* name; const unsigned char* begin; const unsigned char* end; };
extern "C" const Asset kAssets[]; extern "C" const int kAssetCount;

namespace {
// Fonts, layout and styles travel inside the executable.
struct Files : Rml::FileInterface {
    struct Open_ { const Asset* a; std::size_t at; };
    Rml::FileHandle Open(const Rml::String& path) override {
        const auto slash = path.find_last_of("/\\"); const std::string name = slash == std::string::npos ? path : path.substr(slash + 1);
        for (int i = 0; i < kAssetCount; ++i) if (name == kAssets[i].name) return Rml::FileHandle(new Open_{&kAssets[i], 0});
        return 0;
    }
    void Close(Rml::FileHandle f) override { delete reinterpret_cast<Open_*>(f); }
    std::size_t Read(void* b, std::size_t n, Rml::FileHandle f) override { auto* o = reinterpret_cast<Open_*>(f); n = std::min(n, std::size_t(o->a->end - o->a->begin) - o->at); std::memcpy(b, o->a->begin + o->at, n); o->at += n; return n; }
    bool Seek(Rml::FileHandle f, long d, int origin) override { auto* o = reinterpret_cast<Open_*>(f); const long size = long(o->a->end - o->a->begin), to = (origin == SEEK_SET ? 0 : origin == SEEK_CUR ? long(o->at) : size) + d; if (to < 0 || to > size) return false; o->at = std::size_t(to); return true; }
    std::size_t Tell(Rml::FileHandle f) override { return reinterpret_cast<Open_*>(f)->at; }
};
struct System : SystemInterface_SDL {
    using SystemInterface_SDL::SystemInterface_SDL;
    bool LogMessage(Rml::Log::Type t, const Rml::String& m) override { SDL_Log("%s", m.c_str()); if (t <= Rml::Log::LT_WARNING) ++problems; return true; }
    int problems = 0;
};
// The styles use PNG pictures; the renderer of the library only reads TGA.
struct Renderer : RenderInterface_GL3 {
    Rml::TextureHandle LoadTexture(Rml::Vector2i& size, const Rml::String& source) override {
        Rml::String bytes; if (!Rml::GetFileInterface()->LoadFile(source, bytes)) return {};
        SDL_Surface* raw = SDL_LoadPNG_IO(SDL_IOFromConstMem(bytes.data(), bytes.size()), true); if (!raw) return {};
        SDL_Surface* s = SDL_ConvertSurface(raw, SDL_PIXELFORMAT_RGBA32); SDL_DestroySurface(raw); if (!s) return {};
        size = {s->w, s->h}; std::vector<Rml::byte> p(std::size_t(s->w) * std::size_t(s->h) * 4);
        for (int y = 0; y < s->h; ++y) std::memcpy(p.data() + std::size_t(y) * std::size_t(s->w) * 4, static_cast<const Rml::byte*>(s->pixels) + y * s->pitch, std::size_t(s->w) * 4);
        for (std::size_t i = 0; i < p.size(); i += 4) for (int k = 0; k < 3; ++k) p[i + std::size_t(k)] = Rml::byte(p[i + std::size_t(k)] * p[i + 3] / 255);  // colours already multiplied by alpha
        SDL_DestroySurface(s); return GenerateTexture({p.data(), p.size()}, size);
    }
};
using syl::operator""_t;
int fail(const std::string& what) {
    SDL_Log("%s: %s", what.c_str(), SDL_GetError());
#ifndef SYL_DEV
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "War by Rail", (what + "\n" + SDL_GetError()).c_str(), nullptr);
#endif
    return 1;
}
}  // namespace

int main(int argc, char** argv) {
    SDL_SetAppMetadata("War by Rail: Spain 1936", "0.6.0", "war-by-rail");
    SDL_SetHint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, "1");
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS)) return fail("No se ha podido iniciar el juego."_t);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3); SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    int w = 1680, h = 940; bool maximised = true; const char* script = nullptr; std::string save_file;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--size") && i + 2 < argc) { w = std::atoi(argv[++i]); h = std::atoi(argv[++i]); maximised = false; }
        else if (!std::strcmp(argv[i], "--script") && i + 1 < argc) { script = argv[++i]; maximised = false; }
        else if (!std::strcmp(argv[i], "--save") && i + 1 < argc) save_file = argv[++i];
    }
    SDL_Window* window = SDL_CreateWindow("War by Rail", w, h, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_HIDDEN | (maximised ? SDL_WINDOW_MAXIMIZED : 0));
    if (!window) return fail("No se ha podido abrir la ventana. Hace falta OpenGL 3.3."_t);
    SDL_SetWindowMinimumSize(window, 1100, 680);
    SDL_GLContext gl = SDL_GL_CreateContext(window);
    if (!gl || !SDL_GL_MakeCurrent(window, gl)) return fail("Tu tarjeta gráfica no ofrece OpenGL 3.3. Prueba a actualizar el controlador."_t);
    const bool vsync = SDL_GL_SetSwapInterval(1);
    if (!RmlGL3::Initialize()) return fail("No se ha podido cargar OpenGL."_t);
    if (save_file.empty()) {
        char* p = SDL_GetPrefPath(nullptr, "War by Rail"); save_file = std::string(p ? p : "") + "partida.sav"; SDL_free(p);
        // games and language saved under the earlier names of the game
        const auto at = save_file.rfind("War by Rail");
        if (at != std::string::npos && !SDL_GetPathInfo(save_file.c_str(), nullptr))
            for (const char* name : {"Retaguardia", "Sierra y Llano"}) {
                std::string old = save_file; old.replace(at, 11, name);
                if (!SDL_GetPathInfo(old.c_str(), nullptr)) continue;
                SDL_CopyFile(old.c_str(), save_file.c_str());
                const auto beside = [](const std::string& p) { return p.substr(0, p.find_last_of("/\\") + 1) + "idioma.txt"; };
                SDL_CopyFile(beside(old).c_str(), beside(save_file).c_str());
                break;
            }
    }

    int code = 0;
    {
        System system(window); Renderer renderer; Files files;
        Rml::SetSystemInterface(&system); Rml::SetRenderInterface(&renderer); Rml::SetFileInterface(&files); Rml::Initialise();
        using W = Rml::Style::FontWeight;
        auto font = [&](const char* f, const char* family, int weight) { Rml::LoadFontFace(f, family, Rml::Style::FontStyle::Normal, W(weight)); };
        font("Barlow_500Medium.ttf", "Barlow", 400); font("Barlow_600SemiBold.ttf", "Barlow", 600); font("Barlow_700Bold.ttf", "Barlow", 700);
        font("BarlowSemiCondensed_600SemiBold.ttf", "Barlow Semi", 600); font("BarlowSemiCondensed_700Bold.ttf", "Barlow Semi", 700); font("SairaStencilOne.ttf", "Stencil", 400); font("SpecialElite.ttf", "Typed", 400); font("icons.ttf", "Icons", 400);
        Rml::ElementInstancerGeneric<syl::CanvasElement> canvas; Rml::Factory::RegisterElementInstancer("canvas", &canvas);
        SDL_GetWindowSizeInPixels(window, &w, &h);
        Rml::Context* ctx = Rml::CreateContext("main", {w, h}); renderer.SetViewport(w, h);
        // the interface is laid out for 1500 x 840 points; bigger screens get bigger text
        auto scale = [&] { int pw = 0, ph = 0; SDL_GetWindowSizeInPixels(window, &pw, &ph); ctx->SetDensityIndependentPixelRatio(std::clamp(std::min(float(pw) / 1500, float(ph) / 840), .72f, 4.f)); };
        scale();
        {
            syl::App app(ctx, save_file);
            app.toggle_fullscreen = [&] { SDL_SetWindowFullscreen(window, !(SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN)); };
            app.retitle = [&] { SDL_SetWindowTitle(window, syl::game_title().c_str()); };
            if (!app.load()) code = fail("Faltan archivos del juego."_t);
#ifdef SYL_DEV
            syl::Dev dev(script, app, ctx, window);
#else
            (void)script;
#endif
            SDL_ShowWindow(window);
            bool dirty = true;
            while (!code && !app.quit()) {
                SDL_Event ev; bool got = false;
                const bool moving = app.animating();
                if (!moving && !dirty) { const double d = ctx->GetNextUpdateDelay(); got = SDL_WaitEventTimeout(&ev, d > 3600 ? -1 : std::max(1, int(d * 1000))); }
                else got = SDL_PollEvent(&ev);
                bool stop = false;
                for (; got; got = SDL_PollEvent(&ev)) {
                    if (ev.type == SDL_EVENT_QUIT) { stop = true; break; }
                    if (ev.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED || ev.type == SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED) { SDL_GetWindowSizeInPixels(window, &w, &h); if (w > 0 && h > 0) { renderer.SetViewport(w, h); ctx->SetDimensions({w, h}); scale(); app.resized(); } continue; }
                    if (ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat) { if (ev.key.key == SDLK_F11 || (ev.key.key == SDLK_RETURN && (ev.key.mod & SDL_KMOD_ALT))) { app.toggle_fullscreen(); continue; } app.key(RmlSDL::ConvertKey(int(ev.key.key))); if (ev.key.key == SDLK_TAB) continue; }
                    RmlSDL::InputEventHandler(ctx, window, ev);
                }
                if (stop) break;
#ifdef SYL_DEV
                if (!dev.step(system.problems)) { code = dev.code; break; }
#endif
                double now = double(SDL_GetTicksNS()) / 1e9;
#ifdef SYL_DEV
                now += dev.skew();
#endif
                app.update(now);
                ctx->Update();
                if (SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED) { SDL_Delay(50); continue; }
                renderer.Clear(); renderer.BeginFrame(); ctx->Render(); renderer.EndFrame();
#ifdef SYL_DEV
                dev.after_render();
#endif
                SDL_GL_SwapWindow(window);
                if (!vsync) SDL_Delay(12);
                dirty = ctx->GetNextUpdateDelay() <= 0;
#ifdef SYL_DEV
                dirty = dirty || dev.active();
#endif
            }
        }
        Rml::Shutdown();
    }
    RmlGL3::Shutdown(); SDL_GL_DestroyContext(gl); SDL_DestroyWindow(window); SDL_Quit();
    return code;
}
