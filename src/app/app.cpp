#include "app.hpp"
#include "atlas.hpp"
#include <RmlUi/Core/Elements/ElementFormControl.h>
#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_time.h>
#include <SDL3/SDL_locale.h>
#include <algorithm>
#include <cmath>
#include <format>
#include <utility>

namespace syl {
namespace {
struct Listener : Rml::EventListener {
    App* app; explicit Listener(App* a) : app(a) {}
    void ProcessEvent(Rml::Event& e) override { app->on_event(e); }
};
int to_int(std::string_view s) { int v = 0; bool neg = false; for (char c : s) { if (c == '-') neg = true; else if (c >= '0' && c <= '9') v = std::min(v * 10 + c - '0', 100000000); else break; } return neg ? -v : v; }
int second_int(const std::string& s) { const auto p = s.find(' '); return p == std::string::npos ? -1 : to_int(std::string_view(s).substr(p + 1)); }
Rml::Element* with(Rml::Element* e, const char* attribute) { while (e && !e->HasAttribute(attribute)) e = e->GetParentNode(); return e; }
}  // namespace

RMLUI_RTTI_Define(CanvasElement)
App* CanvasElement::app = nullptr;
void CanvasElement::OnRender() {
    if (!app || !GetRenderManager()) return;
    if (dirty_ || canvas_.stale()) {
        const auto size = GetBox().GetSize(Rml::BoxArea::Content);
        for (int i = 0; i < 4; ++i) { canvas_.begin(*GetRenderManager()); app->draw(*this, canvas_, size); if (canvas_.finish()) break; }
        dirty_ = false;
    }
    canvas_.render(GetAbsoluteOffset(Rml::BoxArea::Content));
}

App::App(Rml::Context* c, std::string save_file) : ctx_(c), save_file_(std::move(save_file)) {
    CanvasElement::app = this; listener_ = std::make_unique<Listener>(this);
    for (const ZoneInfo& z : map().zones) { std::vector<Vec> p; for (Point q : z.shape) p.push_back({q.x, q.y}); triangles_.push_back(triangulate(p)); shapes_.push_back(std::move(p)); }
}
App::~App() { if (doc_) { for (const char* n : {"click", "mousedown", "mousemove", "mouseup", "mousescroll", "mouseover", "change"}) doc_->RemoveEventListener(n, listener_.get(), n == std::string_view("mousedown") || n == std::string_view("mousemove")); doc_->Close(); ctx_->Update(); } CanvasElement::app = nullptr; }

bool App::load() {
    {   // the language chosen last time, or the one of the system
        std::size_t n = 0; void* d = SDL_LoadFile(language_file().c_str(), &n); Language l = Language::kEnglish;
        if (d) { if (n && *static_cast<const char*>(d) == 's') l = Language::kSpanish; SDL_free(d); }
        else if (int c = 0; SDL_Locale** v = SDL_GetPreferredLocales(&c)) { if (c && std::string_view(v[0]->language) == "es") l = Language::kSpanish; SDL_free(v); }
        set_language(l); if (retitle) retitle();
    }
    doc_ = ctx_->LoadDocument("ui.rml");
    if (!doc_) return false;
    for (const char* n : {"click", "mouseup", "mousescroll", "mouseover", "change"}) doc_->AddEventListener(n, listener_.get());
    for (const char* n : {"mousedown", "mousemove"}) doc_->AddEventListener(n, listener_.get(), true);
    doc_->Show();
    std::size_t n = 0;
    if (void* d = SDL_LoadFile(save_file_.c_str(), &n)) { Game g; if (syl::load(g, {static_cast<const char*>(d), n}) && !g.over) saved_ = std::move(g); SDL_free(d); }
    refresh();
    return true;
}

std::string App::language_file() const { const auto p = save_file_.find_last_of("/\\"); return (p == std::string::npos ? "" : save_file_.substr(0, p + 1)) + "idioma.txt"; }
void App::choose_language(Language l) {
    set_language(l); const char* s = l == Language::kSpanish ? "es" : "en"; SDL_SaveFile(language_file().c_str(), s, 2);
    if (retitle) retitle();
    refresh(); toast("El juego está en español."_t);
}
// Names and hints of the few things that ui.rml holds.
void App::label_fixed() {
    auto put = [&](const char* id, const std::string& text, const std::string& tip) { auto* e = doc_->GetElementById(id); if (!text.empty()) e->SetInnerRML(text); e->SetAttribute("tip", tip); };
    put("lsupply", "Suministro"_t, "Fábricas, vías y depósitos (Tabulador)"_t); put("ltroops", "Tropas"_t, "Divisiones, movimientos y ataques (Tabulador)"_t);
    put("zin", "", "Acercar (rueda del ratón)"_t); put("zout", "", "Alejar"_t); put("zall", "", "Ver todo el mapa"_t);
}

// --- plumbing ---------------------------------------------------------------------
void App::set(const char* id, const std::string& rml) {
    std::string& old = shown_[id];
    if (old == rml) return;
    old = rml;
    if (auto* e = doc_->GetElementById(id)) { const float y = e->GetScrollTop(); e->SetInnerRML(rml); if (y > 0) { ctx_->Update(); e->SetScrollTop(y); } }
    tip_for_ = nullptr;
}
void App::redraw(const char* id) { if (auto* e = rmlui_dynamic_cast<CanvasElement*>(doc_->GetElementById(id))) e->invalidate(); }
void App::refresh() {
    label_fixed();
    doc_->SetClass("start", view_ == View::kStart); doc_->SetClass("onmap", view_ == View::kMap); doc_->SetClass("page", view_ != View::kMap && view_ != View::kStart);
    const bool atlas = view_ == View::kAtlas; doc_->SetClass("atlas", atlas); if (atlas) doc_->SetClass("page", false);
    if (view_ == View::kStart) { set("startbox", rml_start()); redraw("poster"); return; }
    if (atlas) { set("header", put_in("<div class=\"brand\"><b>{}</b></div>{}<div class=\"grow\"/><button class=\"end\" a=\"leaveatlas\">{}</button>", game_title(), atlas_->rml_clock(), "Volver"_t)); set("left", atlas_->rml_left()); set("right", atlas_->rml_right() + atlas_->rml_war()); return redraw("map"); }
    f_ = g_.forecast(); b_ = g_.balance(f_);
    set("header", rml_header()); set("nav", rml_nav()); set("left", rml_left());
    if (view_ == View::kMap) {
        set("right", rml_right()); set("works", rml_works());
        auto* w = doc_->GetElementById("works"); w->SetClass("gone", layer_ != Layer::kSupply || animating());
        doc_->GetElementById("lsupply")->SetClass("on", layer_ == Layer::kSupply); doc_->GetElementById("ltroops")->SetClass("on", layer_ == Layer::kTroops);
        redraw("map");
    } else {
        set("pagebox", view_ == View::kChain ? rml_chain() : view_ == View::kDivisions ? rml_divisions() : view_ == View::kHome ? rml_home() : view_ == View::kResearch ? rml_research() : view_ == View::kReports ? rml_reports() : rml_help());
        redraw("links");
    }
}
void App::resized() { redraw("map"); redraw("poster"); redraw("links"); }
void App::toast(std::string t) { auto* e = doc_->GetElementById("toast"); e->SetInnerRML(esc(t)); e->SetClass("show", true); toast_until_ = now_ + 3.5; ctx_->RequestNextUpdate(3.6); }
void App::open_dialog(std::string rml, bool wide) {
    const bool same = dialog_open(); dialog_ = std::move(rml); auto* d = doc_->GetElementById("dialog"); const float y = same ? d->GetScrollTop() : 0;
    d->SetInnerRML(dialog_); d->SetClass("wide", wide); doc_->GetElementById("veil")->SetClass("show", true); ctx_->Update(); d->SetScrollTop(y); tip_for_ = nullptr;
}
void App::close_dialog() { dialog_.clear(); doc_->GetElementById("veil")->SetClass("show", false); doc_->GetElementById("dialog")->SetInnerRML(""); tip_for_ = nullptr; }
bool App::animating() const { return !trains_.empty() || view_ == View::kStart || (view_ == View::kAtlas && atlas_ && atlas_->running()); }
void App::update(double now) {
    now_ = now;
    const auto q = std::move(queue_); queue_.clear();
    for (const std::string& a : q) { const auto p = a.find(' '); act(a.substr(0, p), p == std::string::npos ? "" : a.substr(p + 1)); }
    if (toast_until_ > 0 && now_ >= toast_until_) { toast_until_ = 0; doc_->GetElementById("toast")->SetClass("show", false); }
    if (!trains_.empty()) {
        double last = 0; for (const Train& t : trains_) last = std::max(last, double(t.delay) + 1.9);
        if (now_ - trains_start_ > last + .1) { trains_.clear(); refresh(); if (g_.over) show_end(); else show_report(); }
        redraw("map");
    }
    if (view_ == View::kStart) redraw("poster");
    if (view_ == View::kAtlas && atlas_ && atlas_->running()) { if (atlas_->advance(now_)) refresh(); redraw("map"); }
}

// --- games --------------------------------------------------------------------------
void App::autosave() {
    const std::string s = save(g_), tmp = save_file_ + ".tmp";      // a crash while writing never loses the previous save
    if (!SDL_SaveFile(tmp.c_str(), s.data(), s.size()) || !SDL_RenamePath(tmp.c_str(), save_file_.c_str())) toast("No se ha podido guardar la partida."_t);
}
void App::new_game(Side s, int dif) {
    SDL_Time t = 0; SDL_GetCurrentTime(&t);
    g_ = Game(s, dif, std::uint32_t(t ^ (t >> 32))); playing_ = true; saved_.reset(); confirm_new_ = false; cam_ready_ = false;
    view_ = View::kMap; layer_ = Layer::kSupply; zone_ = edge_ = from_ = tool_ = -1; has_draft_ = false; marked_.clear(); autosave(); refresh();
}
void App::leave() {
    if (playing_ && !g_.over) saved_ = g_;
    playing_ = false; view_ = View::kStart; start_time_ = now_; trains_.clear(); refresh();
}
void App::end_week() {
    if (g_.over) return show_end();
    if (!trains_.empty()) { trains_.clear(); refresh(); if (g_.over) show_end(); else show_report(); return; }
    g_.tutorial |= 16; g_.end_week(); marked_.clear(); edge_ = tool_ = from_ = -1; view_ = View::kMap; layer_ = Layer::kSupply; autosave();
    if (g_.over) { refresh(); return show_end(); }
    std::vector<Shipment> s = g_.last.sent; std::erase_if(s, [](const Shipment& x) { return x.qty <= .6; });
    std::stable_sort(s.begin(), s.end(), [](auto& a, auto& b) { return a.qty > b.qty; });
    if (s.size() > 36) s.resize(36);
    for (std::size_t i = 0; i < s.size(); ++i) { Train t; for (int z : s[i].path) t.path.push_back({map().zones[z].pos.x, map().zones[z].pos.y}); t.good = s[i].good; t.delay = float(i % 9) * .1f; t.cars = std::clamp(int(s[i].qty / 4) + 1, 1, 5); trains_.push_back(std::move(t)); }
    trains_start_ = now_; refresh();
    if (trains_.empty()) show_report();
}

// --- selection and orders --------------------------------------------------------------
std::vector<int> App::mine() const { std::vector<int> v; for (std::size_t i = 0; i < g_.units.size(); ++i) if (g_.units[i].side == g_.player) v.push_back(int(i)); return v; }
std::vector<int> App::can_attack(int z) const { std::vector<int> v; if (z >= 0 && !g_.owns(z, g_.player)) for (int i : mine()) if (g_.units[i].ready && map().edge(g_.units[i].zone, z) >= 0) v.push_back(i); return v; }
void App::select_zone(int z) { zone_ = z; edge_ = -1; marked_.clear(); if (z >= 0 && g_.owns(z, g_.player)) for (int i : g_.units_in(z)) if (g_.units[i].ready) marked_.insert(g_.units[i].id); }
void App::done(const Work* w) {
    if (w) { g_.tutorial |= 2; toast("Encargado: "_t + w->name + "."); autosave(); } else toast("Eso ya está en marcha o no se puede."_t);
    refresh();
}
void App::click_zone(int z) {
    if (z < 0) return;
    if (tool_ == kRailTool) {
        if (!g_.owns(z, g_.player)) return toast("Solo en tu territorio."_t);
        if (from_ < 0 || from_ == z) { from_ = from_ == z ? -1 : z; return refresh(); }
        if (map().edge(from_, z) < 0) return toast(put_in("{} y {} no son vecinas."_t, map().zones[from_].name, map().zones[z].name));
        const Work* w = g_.lay_rail(from_, z); from_ = z; return done(w);
    }
    if (tool_ >= 0) {
        if (const std::string no = g_.why_not(Building(tool_), z); !no.empty()) return toast(no);
        const Work* w = g_.build(Building(tool_), z); zone_ = z; edge_ = -1;
        if (int(g_.log.works.size()) >= g_.crews()) tool_ = -1;
        return done(w);
    }
    if (layer_ == Layer::kTroops && zone_ >= 0 && z != zone_ && g_.owns(zone_, g_.player) && !g_.over) {
        std::vector<int> a; for (int i : g_.units_in(zone_)) if (marked_.count(g_.units[i].id) && g_.units[i].ready) a.push_back(i);
        if (!a.empty()) {
            if (!g_.owns(z, g_.player) && map().edge(zone_, z) >= 0) { std::set<int> ids; for (int i : a) ids.insert(g_.units[i].id); return begin_attack(z, ids); }
            std::size_t moved = 0; for (int i : a) moved += g_.move(i, z);
            if (moved) { if (moved < a.size()) toast(put_in("Han ido {}: en cada zona caben {}."_t, moved, kStack)); select_zone(g_.stacked(zone_) ? zone_ : z); autosave(); return refresh(); }
        }
    }
    select_zone(z); refresh();
}
void App::begin_attack(int z, std::set<int> ids) {
    const auto C = can_attack(z); if (C.empty()) return;
    if (ids.empty()) { for (int i : C) if (g_.units[i].ammo > 25 && g_.units[i].morale > 40 && ids.size() < 5) ids.insert(g_.units[i].id); if (ids.empty()) for (int i : C) if (ids.size() < 5) ids.insert(g_.units[i].id); }
    target_ = z; attackers_ = std::move(ids); keep_front_ = true; plan_ = kPlainAttack; show_attack();
}

void App::act(const std::string& v, const std::string& a) {
    const int n = to_int(a);
    if (v == "close") { close_dialog(); if (playing_) refresh(); if (std::exchange(report_, false) && !g_.over && g_.home.dilemma >= 0) show_dilemma(); return; }
    if (v == "fullscreen") { if (toggle_fullscreen) toggle_fullscreen(); return; }
    if (v == "atlas") {
        if (!atlas_) { atlas_ = std::make_unique<Atlas>(); if (!atlas_->load()) { atlas_.reset(); return toast("No se ha podido abrir el mapa."_t); } std::string error; if (!atlas_->start_war(error)) Rml::Log::Message(Rml::Log::LT_WARNING, "scenario: %s", error.c_str()); }
        view_ = View::kAtlas; return refresh();
    }
    if (view_ == View::kAtlas) {
        const auto s = map_size();
        if (v == "leaveatlas") { view_ = View::kStart; atlas_.reset(); return refresh(); }
        if (v == "zoom") { if (n) atlas_->zoom(n > 0 ? 1.5f : 1 / 1.5f, {s.x / 2, s.y / 2}, s); else atlas_->whole(s); return redraw("map"); }
        if (v == "war") atlas_->play(n);
        if (v == "cut") atlas_->cut_here();
        if (v == "priority") atlas_->set_priority(n, second_int(a));
        if (v == "place") atlas_->centre(n, s, ctx_->GetDensityIndependentPixelRatio());
        if (v == "show") atlas_->toggle(n);
        if (v == "hex") atlas_->pick(n);
        if (v == "town") atlas_->go(n, s, ctx_->GetDensityIndependentPixelRatio());
        if (v == "measure") { if (a == "off") atlas_->stop_measuring(); else atlas_->measure(); }
        if (v != "fullscreen" && v != "close") return refresh();
    }
    if (v == "lang") return choose_language(language() == Language::kEnglish ? Language::kSpanish : Language::kEnglish);
    if (v == "exit") { quit_ = true; return; }
    if (view_ == View::kStart) {
        if (v == "side") start_side_ = n ? kNational : kRepublic;
        else if (v == "level") start_dif_ = std::clamp(n, 0, 2);
        else if (v == "continue" && saved_) { g_ = *saved_; saved_.reset(); playing_ = true; cam_ready_ = false; view_ = View::kMap; layer_ = Layer::kSupply; zone_ = edge_ = from_ = tool_ = -1; has_draft_ = false; marked_.clear(); }
        else if (v == "new") { if (saved_ && !confirm_new_) confirm_new_ = true; else return new_game(start_side_, start_dif_); }
        return refresh();
    }
    if (!playing_) return;
    if (v == "endweek") { close_dialog(); report_ = false; return end_week(); }
    if (!trains_.empty()) return;                          // only the animation is running
    if (v == "menu") { close_dialog(); return leave(); }
    if (v == "view") {
        view_ = a == "map" ? View::kMap : a == "chain" ? View::kChain : a == "divisions" ? View::kDivisions : a == "home" ? View::kHome : a == "research" ? View::kResearch : a == "reports" ? View::kReports : View::kHelp; tool_ = from_ = -1;
        if (view_ == View::kChain) g_.tutorial |= 1;
        doc_->GetElementById("pagebox")->SetScrollTop(0);
        if (view_ == View::kDivisions) {
            auto& d = g_.sides[g_.player].designs; if (!has_draft_ && !d.empty()) { design_ = 0; draft_ = d[0]; has_draft_ = true; }
            bool ok = false; int first = -1; for (const Site& s : g_.log.sites) if (s.kind == kTraining && g_.works_here(s)) { if (first < 0) first = s.zone; ok |= s.zone == design_zone_; } if (!ok) design_zone_ = first;
        }
        return refresh();
    }
    if (v == "layer") { layer_ = n ? Layer::kTroops : Layer::kSupply; tool_ = from_ = edge_ = -1; return refresh(); }
    if (v == "zoom") { const auto s = map_size(); if (!n) { cam_ready_ = false; home_camera(); const float k = std::max(s.x / map().w, s.y / map().h); cam_ = {0, 0, k}; clamp_camera(); } else zoom(n > 0 ? 1.35f : 1 / 1.35f, {s.x / 2, s.y / 2}); return redraw("map"); }
    if (v == "go" || v == "gotroops") { if (n < 0 || n >= kZones) return; close_dialog(); view_ = View::kMap; if (v == "gotroops") layer_ = Layer::kTroops; tool_ = from_ = -1; select_zone(n); const auto s = map_size(); const Point p = map().zones[n].pos; const Vec at{p.x * cam_.k + cam_.x, p.y * cam_.k + cam_.y}; if (s.x > 0 && (at.x < 60 || at.y < 60 || at.x > s.x - 60 || at.y > s.y - 170)) { cam_.x += s.x / 2 - at.x; cam_.y += s.y * .4f - at.y; clamp_camera(); } return refresh(); }
    if (v == "edge") { if (n < 0 || n >= int(map().edges.size())) return; view_ = View::kMap; layer_ = Layer::kSupply; zone_ = tool_ = -1; edge_ = n; return refresh(); }
    if (v == "unit") return show_unit(n);
    if (v == "incident") return show_incident(n);
    if (v == "weekly") return show_report();
    if (v == "spot") {
        report_ = false;
        const Incident* i = incident(n); if (!i) return;
        close_dialog(); view_ = View::kMap; layer_ = i->kind == Kind::kBattle || i->kind == Kind::kStrike ? Layer::kTroops : Layer::kSupply; tool_ = from_ = zone_ = edge_ = -1; marked_.clear();
        refresh(); ctx_->Update(); const auto s = map_size(); const Point p = spot(*i); cam_.k = std::max(cam_.k, 1.1f * ctx_->GetDensityIndependentPixelRatio()); cam_.x = s.x / 2 - p.x * cam_.k; cam_.y = s.y * .42f - p.y * cam_.k; clamp_camera(); return redraw("map");
    }
    if (v == "hidesteps") { g_.tutorial |= 256; return refresh(); }
    if (g_.over) return;
    // orders
    if (v == "tool") { view_ = View::kMap; layer_ = Layer::kSupply; tool_ = n == tool_ ? -1 : n == kRailTool || (n >= 0 && n < kBuildings) ? n : -1; from_ = -1; return refresh(); }
    if (v == "zone") return click_zone(n);
    if (v == "upgrade") return done(g_.upgrade(n));
    if (v == "repair") { const Work* w = g_.repair(n); if (dialog_open()) close_dialog(); return done(w); }
    if (v == "mend") { const Work* w = g_.mend(n); if (dialog_open()) close_dialog(); return done(w); }
    if (v == "repairall") { const int k = g_.repair_all(); toast(k ? put_in("Reparaciones encargadas: {}."_t, k) : "Todo lo dañado ya está en obras."_t); autosave(); return refresh(); }
    if (v == "trucks") { g_.set_truck_share(n); autosave(); return refresh(); }
    if (v == "rail") { if (n < 0 || n >= int(map().edges.size())) return; return done(g_.lay_rail(map().edges[n].a, map().edges[n].b)); }
    if (v == "cancel") { g_.cancel_work(n); autosave(); return refresh(); }
    if (v == "product") { if (const int p = second_int(a); p < 0) g_.set_automatic(n); else g_.set_product(n, Good(p)); autosave(); return refresh(); }
    if (v == "first") { if (n > 0 && n < kPriorities) std::swap(g_.log.order[n - 1], g_.log.order[n]); autosave(); return refresh(); }
    if (v == "law") { if (!g_.set_law(Law(n), second_int(a))) toast("Una ley no se puede volver a cambiar hasta pasadas tres semanas."_t); autosave(); return refresh(); }
    if (v == "buy") { if (!g_.buy(n, second_int(a) == 1)) toast(g_.home.orders.size() >= 8 ? "No caben más pedidos: espera a que lleguen."_t : "No te llegan los fondos."_t); else toast("Pedido hecho. Llegará a la estación de llegadas."_t); autosave(); return refresh(); }
    if (v == "export") { g_.set_export(Good(n), second_int(a)); autosave(); return refresh(); }
    if (v == "dilemma") { if (g_.home.dilemma >= 0) show_dilemma(); return; }
    if (v == "choose") { g_.choose(n); if (g_.home.dilemma < 0) close_dialog(); autosave(); return refresh(); }
    if (v == "sabotage" || v == "spies") {
        const std::size_t old = g_.news.size(); const bool ok = v == "spies" ? g_.hire_spies() : g_.sabotage();
        toast(!ok ? "No te llegan los fondos."_t : v == "spies" ? "Durante cuatro semanas verás todas las divisiones enemigas."_t : g_.news.size() > old ? g_.news.back() : ""); autosave(); return refresh();
    }
    if (v == "bomb") { toast(g_.bomb(n) ? "Bombardeado: menos trincheras, menos moral y algunas bajas."_t : "Solo un bombardeo por semana, y cuesta 12 fondos."_t); autosave(); return refresh(); }
    if (v == "pause") { if (const Site* s = g_.site(n)) g_.set_paused(n, !s->paused); autosave(); return refresh(); }
    if (v == "orders") {                                   // "orders unit stance care"
        const auto p = a.find(' '), q = a.find(' ', p + 1); if (q == std::string::npos) return;
        g_.set_orders(n, Stance(to_int(std::string_view(a).substr(p + 1))), Care(to_int(std::string_view(a).substr(q + 1)))); autosave(); refresh(); return show_unit(n);
    }
    if (v == "plan") { if (n >= 0 && n < kPlans) plan_ = Plan(n); return show_attack(); }
    if (v == "mark") { if (!marked_.erase(n)) marked_.insert(n); return refresh(); }
    if (v == "attack") return begin_attack(n, {});
    if (v == "pick") { if (!attackers_.erase(n) && attackers_.size() < 5) attackers_.insert(n); return show_attack(); }
    if (v == "keep") { keep_front_ = !keep_front_; return show_attack(); }
    if (v == "fight") {
        std::vector<int> A; for (int i : can_attack(target_)) if (attackers_.count(g_.units[i].id)) A.push_back(i);
        if (A.empty()) return;
        const Battle b = g_.attack(A, target_, keep_front_, plan_); if (b.attackers.empty()) return close_dialog(); zone_ = target_; marked_.clear(); autosave(); refresh();
        if (g_.over) return show_end();
        std::string h = rml_battle(b, true) + rml_toll(b.toll) + "<h3>Lo que contó</h3>"_t;
        for (const Factor& f : b.factors) h += put_in("<div class=\"factor {}\"><b>{}</b><span>{}</span></div>", f.good ? "good" : "bad", f.good ? "+" : "−", esc(f.text));
        return open_dialog(h + "<div class=\"actions\"><button class=\"b main\" a=\"close\">Seguir</button></div>"_t);
    }
    auto& S = g_.sides[g_.player];
    if (v == "tech") {
        if (n < 0 || n >= kPlayerTechs || !g_.open(Tech(n))) return;
        auto& r = S.researching; if (auto it = std::find(r.begin(), r.end(), Tech(n)); it != r.end()) r.erase(it); else { if (r.size() >= 2) r.erase(r.begin()); r.push_back(Tech(n)); }
        g_.tutorial |= 8; autosave(); return refresh();
    }
    if (v == "design") {
        if (n >= 0 && n < int(S.designs.size())) design_ = n, draft_ = S.designs[std::size_t(n)];
        else design_ = -1, draft_ = {"Diseño nuevo"_t, {{kInfantry, kInfantry, kEmpty, kEmpty}}, {kEmpty, kEmpty, kEmpty}};
        return refresh();
    }
    if (v == "addreg") { if (draft_.regiments.size() < 3) draft_.regiments.push_back({kInfantry, kInfantry, kEmpty, kEmpty}); return refresh(); }
    if (v == "delreg") { if (draft_.regiments.size() > 1 && n >= 0 && n < int(draft_.regiments.size())) draft_.regiments.erase(draft_.regiments.begin() + n); return refresh(); }
    if (v == "slot") {                                     // "slot regiment index battalion"; regiment -1 is the support column
        const auto p = a.find(' '), q = a.find(' ', p + 1); if (q == std::string::npos) return;
        const int i = to_int(a.substr(p + 1)), b = to_int(a.substr(q + 1)); if (b < -1 || b >= kBattalions || i < 0) return;
        if (n < 0 && i < 3) draft_.support[std::size_t(i)] = Battalion(b); else if (n >= 0 && n < int(draft_.regiments.size()) && i < 4) draft_.regiments[std::size_t(n)][std::size_t(i)] = Battalion(b);
        return refresh();
    }
    if (v == "centre") { design_zone_ = n; return refresh(); }
    if (v == "savedesign") { if (design_ < 0) { S.designs.push_back(draft_); design_ = int(S.designs.size()) - 1; } else S.designs[std::size_t(design_)] = draft_; autosave(); toast("Diseño guardado: "_t + tr(draft_.name) + "."); return refresh(); }
    if (v == "raise") { if (g_.raise(draft_, design_zone_)) { g_.tutorial |= 4; autosave(); toast("Encargada. Los trenes empiezan a llevarle gente y armas."_t); refresh(); if (auto* p = doc_->GetElementById("pagebox")) p->SetScrollTop(0); } return; }
    if (v == "drop") { g_.cancel_raising(n); autosave(); return refresh(); }
}

void App::key(Rml::Input::KeyIdentifier k) {
    using namespace Rml::Input;
    if (auto* f = ctx_->GetFocusElement(); f && f->GetTagName() == "input") return;
    if (view_ == View::kAtlas) { if (k == KI_ESCAPE) queue("leaveatlas"); if (k == KI_SPACE) queue("war 1"); if (k == KI_ADD || k == KI_OEM_PLUS) queue("zoom 1"); if (k == KI_SUBTRACT || k == KI_OEM_MINUS) queue("zoom -1"); return; }
    if (view_ == View::kStart) { if (k == KI_RETURN) queue(saved_ ? "continue" : "new"); return; }
    if (k == KI_ESCAPE) { if (dialog_open()) queue("close"); else if (tool_ >= 0) queue("tool -1"); else if (view_ != View::kMap) queue("view map"); else if (zone_ >= 0 || edge_ >= 0) { select_zone(-1); refresh(); } return; }
    if (k == KI_RETURN) return queue(dialog_open() ? "close" : "endweek");
    if (dialog_open()) return;
    static constexpr const char* views[] = {"map", "chain", "divisions", "home", "research", "reports", "help"};
    if (k >= KI_1 && k <= KI_7) return queue(std::string("view ") + views[k - KI_1]);
    if (k == KI_TAB && view_ == View::kMap) return queue(layer_ == Layer::kSupply ? "layer 1" : "layer 0");
    if (k == KI_ADD || k == KI_OEM_PLUS) queue("zoom 1");
    if (k == KI_SUBTRACT || k == KI_OEM_MINUS) queue("zoom -1");
}

// --- mouse -----------------------------------------------------------------------------
void App::on_event(Rml::Event& e) {
    Rml::Element* t = e.GetTargetElement(); const Rml::String type = e.GetType();
    if (!t) return;
    if (type == "change") {
        if (t->GetId() == "find" && atlas_) { if (auto* f = rmlui_dynamic_cast<Rml::ElementFormControl*>(t)) if (auto* o = doc_->GetElementById("found")) o->SetInnerRML(atlas_->rml_found(f->GetValue())); return; }
        if (auto* s = with(t, "slot")) { if (auto* f = rmlui_dynamic_cast<Rml::ElementFormControl*>(s)) queue("slot " + s->GetAttribute<Rml::String>("slot", "") + " " + f->GetValue()); }
        else if (t->GetId() == "dname") { if (auto* f = rmlui_dynamic_cast<Rml::ElementFormControl*>(t)) { draft_.name = f->GetValue().empty() ? "Sin nombre"_t : f->GetValue(); } }
        return;
    }
    if (type == "mouseover") {
        auto* tip = doc_->GetElementById("tip"); auto* s = with(t, "tip");
        if (s != tip_for_) { tip_for_ = s; tip->SetClass("show", s != nullptr); if (s) tip->SetInnerRML(esc(s->GetAttribute<Rml::String>("tip", ""))); }
        return;
    }
    const Vec p{e.GetParameter<float>("mouse_x", 0), e.GetParameter<float>("mouse_y", 0)};
    if (type == "mousemove" && tip_for_) {
        auto* tip = doc_->GetElementById("tip"); const auto s = tip->GetBox().GetSize(Rml::BoxArea::Border); const auto d = ctx_->GetDimensions(); const float dp = ctx_->GetDensityIndependentPixelRatio();
        const float x = std::clamp(p.x + 14 * dp, 6 * dp, std::max(6 * dp, float(d.x) - s.x - 8 * dp)), y = p.y + 20 * dp + s.y > float(d.y) ? p.y - s.y - 10 * dp : p.y + 20 * dp;
        tip->SetProperty("left", put_in("{:.0f}px", x)); tip->SetProperty("top", put_in("{:.0f}px", y));
    }
    auto* m = doc_->GetElementById("map"); const auto o = m->GetAbsoluteOffset(Rml::BoxArea::Content); const Vec q{p.x - o.x, p.y - o.y}; const bool on_map = t->GetId() == "map" && view_ == View::kMap && !dialog_open();
    if (view_ == View::kAtlas && atlas_) {
        const bool over = t->GetId() == "map" && !dialog_open();
        if (type == "mousedown" && over) { dragging_ = true; moved_ = false; press_ = q; press_cam_ = atlas_->camera(); }
        else if (type == "mousemove" && dragging_) { const Vec d = q - press_; if (std::hypot(d.x, d.y) > 6 * ctx_->GetDensityIndependentPixelRatio()) moved_ = true; if (moved_) { atlas_->drag(press_cam_, d, map_size()); redraw("map"); } }
        else if (type == "mousemove") { if (atlas_->hover(over ? atlas_->at(q) : -1)) redraw("map"); }
        else if (type == "mouseup") { if (std::exchange(dragging_, false) && !moved_) queue(put_in("hex {}", atlas_->at(q))); }
        else if (type == "mousescroll" && over) { atlas_->zoom(std::exp(-e.GetParameter<float>("wheel_delta_y", 0) * .2f), q, map_size()); redraw("map"); e.StopPropagation(); }
        if (type != "click") return;
    }
    if (type == "mousedown" && on_map && trains_.empty()) { dragging_ = true; moved_ = false; press_ = q; press_cam_ = cam_; return; }
    if (type == "mousemove") {
        if (dragging_) {
            const Vec d = q - press_; if (std::hypot(d.x, d.y) > 6 * ctx_->GetDensityIndependentPixelRatio()) moved_ = true;
            if (moved_) { cam_.x = press_cam_.x + d.x; cam_.y = press_cam_.y + d.y; clamp_camera(); redraw("map"); }
        } else { const int h = on_map && trains_.empty() ? zone_at(q) : -1; if (h != hover_) { hover_ = h; redraw("map"); } }
        return;
    }
    if (type == "mouseup") {
        const bool click = dragging_ && !moved_; dragging_ = false;
        if (!trains_.empty()) return queue("endweek");     // a click skips the animation
        if (!click) return;
        if (const int i = tool_ < 0 ? incident_at(q) : 0) return queue(put_in("incident {}", i));
        const Hit* top = hit_at(q);                        // a card, a name or a number drawn over a railway takes the click
        if (const int s = layer_ == Layer::kSupply && tool_ < 0 ? top ? top->edge : edge_at(q) : -1; s >= 0) return queue(put_in("edge {}", s));
        const int z = zone_at(q);
        if (z >= 0) { if (g_.over) { select_zone(z); refresh(); } else queue(put_in("zone {}", z)); }
        return;
    }
    if (type == "mousescroll") { if (on_map) { zoom(std::exp(-e.GetParameter<float>("wheel_delta_y", 0) * .16f), q); redraw("map"); e.StopPropagation(); } return; }
    if (type == "click") {
        if (t->GetId() == "veil") return queue("close");
        if (auto* s = with(t, "a")) queue(s->GetAttribute<Rml::String>("a", ""));
    }
}

// --- camera ------------------------------------------------------------------------------
Rml::Vector2f App::map_size() const { return doc_->GetElementById("map")->GetBox().GetSize(Rml::BoxArea::Content); }
void App::home_camera() {
    const auto s = map_size(); if (s.x < 10) return;
    const Point p = map().zones[kMadrid].pos; cam_.k = std::max(s.x / map().w, s.y / map().h) * 1.22f; cam_.x = s.x * .5f - p.x * cam_.k; cam_.y = s.y * .43f - p.y * cam_.k; cam_ready_ = true; clamp_camera();
}
void App::clamp_camera() {
    const auto s = map_size(); const float lo = std::min(s.x / map().w, s.y / map().h) * .95f, hi = std::max(s.x / map().w, s.y / map().h) * 5;
    cam_.k = std::clamp(cam_.k, lo, hi); const float w = map().w * cam_.k, h = map().h * cam_.k, mx = s.x * .25f, my = s.y * .3f;   // some slack around the edges
    cam_.x = w + 2 * mx < s.x ? (s.x - w) / 2 : std::clamp(cam_.x, s.x - w - mx, mx); cam_.y = h + 2 * my < s.y ? (s.y - h) / 2 : std::clamp(cam_.y, s.y - h - my, my);
}
void App::zoom(float f, Vec at) { const float k0 = cam_.k; const Vec m = to_map(at); cam_.k *= f; const auto s = map_size(); cam_.k = std::clamp(cam_.k, std::min(s.x / map().w, s.y / map().h) * .95f, std::max(s.x / map().w, s.y / map().h) * 5); if (cam_.k == k0) return; cam_.x = at.x - m.x * cam_.k; cam_.y = at.y - m.y * cam_.k; clamp_camera(); }
Vec App::to_map(Vec s) const { return {(s.x - cam_.x) / cam_.k, (s.y - cam_.y) / cam_.k}; }
int App::zone_at(Vec s) const { const Vec p = to_map(s); for (int z = 0; z < kZones; ++z) if (inside(shapes_[z], p)) return z; return -1; }
int App::edge_at(Vec s) const {
    const Vec p = to_map(s); const float dp = ctx_->GetDensityIndependentPixelRatio(); int best = -1; float bd = 13 * dp / cam_.k;
    for (std::size_t e = 0; e < map().edges.size(); ++e) {
        const EdgeInfo& i = map().edges[e]; if ((!g_.log.rail[e] && f_.t.used[e] < .5) || !g_.owns(i.a, g_.player) || !g_.owns(i.b, g_.player)) continue;
        const Point a = map().zones[i.a].pos, b = map().zones[i.b].pos; const Vec A{a.x, a.y}, d{b.x - a.x, b.y - a.y}; const float l2 = d.x * d.x + d.y * d.y, t = ((p.x - A.x) * d.x + (p.y - A.y) * d.y) / l2;
        if (t < .2f || t > .8f) continue;                  // the ends belong to the zones
        const Vec c = A + d * t; const float q = std::hypot(p.x - c.x, p.y - c.y); if (q < bd) bd = q, best = int(e);
    }
    return best;
}
}  // namespace syl
