// Test driver, only in development builds: plays a script with real mouse input,
// takes pictures and clicks at random looking for crashes.
#pragma once
#include "app.hpp"
#include <SDL3/SDL.h>
#include <fstream>
#include <random>

namespace syl {
class Dev {
public:
    Dev(const char* file, App& a, Rml::Context* c, SDL_Window* w) : app_(a), ctx_(c), win_(w) { if (file) { std::ifstream f(file); std::string l; while (std::getline(f, l)) if (!l.empty() && l[0] != '#') lines_.push_back(l); on_ = true; } }
    int code = 0;
    double skew() const { return fake_; }                  // the monkey is faster than the clock
    bool active() const { return on_; }
    // false: the script has ended
    bool step(int problems) {
        if (!on_ || !shot_.empty()) return true;
        if (SDL_GetTicks() < wait_) return true;
        if (monkeys_ > 0) { for (int i = 0; i < 15 && monkeys_ > 0; ++i) { --monkeys_; monkey(); fake_ += .21; app_.update(double(SDL_GetTicksNS()) / 1e9 + fake_); ctx_->Update(); } return true; }
        if (at_ >= lines_.size()) { SDL_Log("SCRIPT END problems=%d weeks=%d", problems, weeks_); code = problems ? 3 : 0; return false; }
        const std::string l = lines_[at_++]; const auto p = l.find(' '); const std::string v = l.substr(0, p), a = p == std::string::npos ? "" : l.substr(p + 1);
        if (v == "wait") wait_ = SDL_GetTicks() + Uint64(std::atoi(a.c_str()));
        else if (v == "act") app_.queue(a);
        else if (v == "shot") { shot_ = a; frames_ = 3; }
        else if (v == "click") { Rml::Element* e = ctx_->GetDocument(0)->QuerySelector(a); if (!e) { SDL_Log("NOT FOUND %s", a.c_str()); code = 2; return false; } press(e); }
        else if (v == "at") { int x = 0, y = 0; std::sscanf(a.c_str(), "%d %d", &x, &y); ctx_->ProcessMouseMove(x, y, 0); ctx_->ProcessMouseButtonDown(0, 0); ctx_->ProcessMouseButtonUp(0, 0); }
        else if (v == "type") ctx_->ProcessTextInput(a);
        else if (v == "move") { int x = 0, y = 0; std::sscanf(a.c_str(), "%d %d", &x, &y); ctx_->ProcessMouseMove(x, y, 0); }
        else if (v == "monkey") { unsigned s = 1; std::sscanf(a.c_str(), "%d %u", &monkeys_, &s); rng_.seed(s); }
        return true;
    }
    void after_render() {
        if (shot_.empty() || --frames_ > 0) return;
        int w = 0, h = 0; SDL_GetWindowSizeInPixels(win_, &w, &h); SDL_Surface* s = SDL_CreateSurface(w, h, SDL_PIXELFORMAT_RGBA32);
        using Read = void(SDLCALL*)(int, int, int, int, unsigned, unsigned, void*); reinterpret_cast<Read>(SDL_GL_GetProcAddress("glReadPixels"))(0, 0, w, h, 0x1908, 0x1401, s->pixels);
        SDL_FlipSurface(s, SDL_FLIP_VERTICAL); SDL_Surface* o = SDL_ConvertSurface(s, SDL_PIXELFORMAT_BGR24); SDL_SaveBMP(o, shot_.c_str()); SDL_DestroySurface(o); SDL_DestroySurface(s); shot_.clear();
    }
private:
    void press(Rml::Element* e) { e->ScrollIntoView(Rml::ScrollIntoViewOptions(Rml::ScrollAlignment::Nearest)); ctx_->Update(); const auto o = e->GetAbsoluteOffset(Rml::BoxArea::Border); const auto s = e->GetBox().GetSize(Rml::BoxArea::Border); ctx_->ProcessMouseMove(int(o.x + s.x / 2), int(o.y + s.y / 2), 0); ctx_->ProcessMouseButtonDown(0, 0); ctx_->ProcessMouseButtonUp(0, 0); }
    void monkey() {
        const auto d = ctx_->GetDimensions(); const unsigned r = rng_() % 100;
        if (app_.game() && app_.game()->week != last_) { last_ = app_.game()->week; ++weeks_; }
        if (r < 6) { app_.queue("endweek"); return; }
        if (r < 40) { ctx_->ProcessMouseMove(int(rng_() % unsigned(d.x)), int(rng_() % unsigned(d.y)), 0); ctx_->ProcessMouseButtonDown(0, 0); if (rng_() % 5 == 0) ctx_->ProcessMouseMove(int(rng_() % unsigned(d.x)), int(rng_() % unsigned(d.y)), 0); ctx_->ProcessMouseButtonUp(0, 0); return; }
        if (r < 44) { ctx_->ProcessMouseWheel(Rml::Vector2f(0, rng_() % 2 ? 1.f : -1.f), 0); return; }
        if (r < 50) { static constexpr Rml::Input::KeyIdentifier k[] = {Rml::Input::KI_ESCAPE, Rml::Input::KI_RETURN, Rml::Input::KI_TAB, Rml::Input::KI_1, Rml::Input::KI_2, Rml::Input::KI_3, Rml::Input::KI_4, Rml::Input::KI_5}; app_.key(k[rng_() % 8]); return; }
        Rml::ElementList l; auto* doc = ctx_->GetDocument(0); (app_.dialog_open() ? doc->GetElementById("dialog") : static_cast<Rml::Element*>(doc))->QuerySelectorAll(l, rng_() % 9 ? "[a]" : "select");
        std::erase_if(l, [](Rml::Element* e) { return !e->IsVisible(true) || e->GetAttribute<Rml::String>("a", "") == "exit" || e->GetAttribute<Rml::String>("a", "") == "fullscreen"; });
        if (!l.empty()) press(l[rng_() % l.size()]);
    }
    App& app_; Rml::Context* ctx_; SDL_Window* win_; std::vector<std::string> lines_; std::size_t at_ = 0; bool on_ = false; Uint64 wait_ = 0; std::string shot_; double fake_ = 0; int frames_ = 0, monkeys_ = 0, weeks_ = 0, last_ = 0; std::mt19937 rng_;
};
}  // namespace syl
