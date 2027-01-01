// The war running on the big map: the clock, trains on the move, cuts, depots and the timetable.
// It only reads the world and gives orders; the rules are in src/engine.
#include "atlas.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>

namespace syl {
namespace {
constexpr std::uint32_t kInk = 0x1c1f15, kPaper = 0xe9dfbf, kAlarm = 0xd8281c;
std::uint32_t side_color(Holder h) { return h == Holder::kRepublic ? kSideColor[0] : h == Holder::kNational ? kSideColor[1] : 0x6b6f66; }
std::string cargo_name(int k) { const std::string n[war::kCargoes] = {"Víveres"_t, "Munición"_t, "Armas"_t, "Combustible"_t, "Carbón"_t, "Materiales"_t}; return n[k]; }
std::string tonnes(std::int64_t kg) { return put_in("{} t", number(double(kg) / 1000)); }
std::string row(const std::string& a, const std::string& b) { return put_in("<div class=\"row\"><span>{}</span><b>{}</b></div>", a, b); }
std::string span_of(int minutes) { return minutes < 60 ? put_in("{} min", minutes) : put_in("{} h {} min", minutes / 60, minutes % 60); }
float progress(const war::Engine& e, const war::Train& t) { return float(t.at) + (t.at + 1 < int(t.path.size()) ? float(t.done) / float(e.minutes(t.path[std::size_t(t.at)], t.path[std::size_t(t.at + 1)])) : 0); }
}  // namespace

bool Atlas::start_war(std::string& error) {
    Rml::String text; if (!Rml::GetFileInterface()->LoadFile("july_1936.txt", text)) return false;
    auto w = war::read_scenario(map_, text, error); if (!w) return false;
    engine_ = std::make_unique<war::Engine>(map_); war_ = std::move(*w); return true;
}
void Atlas::play(int speed) { speed_ = speed == speed_ ? 0 : speed; last_ = -1; }
// Runs the hours that have gone by; true if any has, so the panels have something new to say.
bool Atlas::advance(double now) {
    if (!engine_ || !speed_) return false;
    if (last_ >= 0) fraction_ += std::min(.25, now - last_) * (speed_ == 1 ? 1.5 : 10);
    last_ = now; bool hour = false;
    for (; fraction_ >= 1; fraction_ -= 1, hour = true) {
        before_.clear(); for (const war::Train& t : war_.trains) before_[t.id] = {progress(*engine_, t), t.path.front(), int(t.path.size())};
        engine_->tick(war_);
    }
    return hour;
}
// Both only to try the engine: nobody plays a side here yet, so the screen may cut lines and change
// the timetable of either. When sides are chosen, orders go out in the name of the player's.
void Atlas::cut_here() {
    if (!engine_ || pick_ < 0) return;
    for (int d = 0; d < 6; ++d) if (map_.rail[std::size_t(pick_)] >> d & 1) { engine_->cut(war_, engine_->link(pick_, d), 48); return; }
}
void Atlas::set_priority(int service, int priority) {
    const war::Service* s = war::find(war_.services, service); if (!s) return;
    const war::Depot* d = war::find(war_.depots, s->from); if (d) engine_->give(war_, d->side, war::SetService{service, priority, s->running});
}
std::string Atlas::town_name(int hex) const { const int t = map_.near_town(hex); return t < 0 ? "–" : esc(map_.towns[std::size_t(t)].name); }
std::string Atlas::depot_name(int id) const { const war::Depot* d = war::find(war_.depots, id); return d ? town_name(d->hex) : "–"; }

// --- picture --------------------------------------------------------------------------
void Atlas::draw_war(Canvas& c, Rml::Vector2f size, float dp) const {
    if (!engine_) return;
    const float cell = map_.size * cam_.k, r = std::clamp(cell * .45f, 6.5f * dp, 11 * dp);
    auto seen = [&](Vec p) { return p.x > -40 && p.y > -40 && p.x < size.x + 40 && p.y < size.y + 40; };
    for (const war::Break& b : war_.breaks) {
        const int a = b.link / 6; const Vec p = (S(a) + S(map_.next(a, b.link % 6))) * .5f; if (!seen(p)) continue;
        for (float w : {7.f, 4.f}) { const Ink k{w > 5 ? kPaper : kAlarm}; c.line(p + Vec{-r, -r}, p + Vec{r, r}, w * dp, k); c.line(p + Vec{-r, r}, p + Vec{r, -r}, w * dp, k); }
    }
    for (const war::Depot& d : war_.depots) { const Vec p = S(d.hex); if (seen(p)) c.ring(p, r + 5 * dp, 3.4f * dp, {kPaper}), c.ring(p, r + 4.4f * dp, 2.2f * dp, {side_color(d.side)}); }
    for (const war::Train& t : war_.trains) {
        float at = progress(*engine_, t);                   // drawn between the last hour and this one
        if (const auto i = before_.find(t.id); i != before_.end() && i->second.first == t.path.front() && i->second.steps == int(t.path.size())) at = i->second.at + (at - i->second.at) * float(speed_ ? fraction_ : 1);
        const std::size_t k = std::min(std::size_t(at), t.path.size() - 1), n = std::min(k + 1, t.path.size() - 1);
        const Vec p = S(t.path[k]) + (S(t.path[n]) - S(t.path[k])) * (at - float(k)); if (!seen(p)) continue;
        c.box(p.x - r, p.y - r * .7f, 2 * r, 1.4f * r, 3 * dp, {t.halted ? kAlarm : kPaper});
        c.box(p.x - r + 1.7f * dp, p.y - r * .7f + 1.7f * dp, 2 * r - 3.4f * dp, 1.4f * r - 3.4f * dp, 2 * dp, {t.home ? 0x9aa3a0u : side_color(t.side)});
    }
}

// --- words ------------------------------------------------------------------------------
std::string Atlas::clock(int hour) const {
    using namespace std::chrono;
    const sys_days start = year{war_.year} / month{unsigned(war_.month)} / day{unsigned(war_.day)}; const year_month_day d{start + days{hour / 24}};
    const std::string names[12] = {"enero"_t, "febrero"_t, "marzo"_t, "abril"_t, "mayo"_t, "junio"_t, "julio"_t, "agosto"_t, "septiembre"_t, "octubre"_t, "noviembre"_t, "diciembre"_t};
    return put_in("{} de {} de {}, {}:00"_t, unsigned(d.day()), names[unsigned(d.month()) - 1], int(d.year()), hour % 24);
}
std::string Atlas::rml_clock() const {
    if (!engine_) return "";
    return put_in("<div class=\"brand wide\"><b>{}</b><span>{}</span></div>", clock(war_.hour), put_in("{} trenes en marcha"_t, int(war_.trains.size())))
        + put_in("<button class=\"b {}\" a=\"war 1\">{}</button><button class=\"b {}\" a=\"war 2\">{}</button>", speed_ == 1 ? "on" : "", speed_ == 1 ? "Parar"_t : "Poner en marcha"_t, speed_ == 2 ? "on" : "", speed_ == 2 ? "Parar"_t : "Más rápido"_t);
}
std::string Atlas::tell(const war::Event& e) const {
    const std::string where = town_name(e.hex);
    switch (e.what) {
        case war::What::kDeparted: return put_in("Sale de {} un tren con {} para {}."_t, where, tonnes(e.a), depot_name(int(e.b)));
        case war::What::kArrived: return e.b < 60 ? put_in("Llegan {} a {}, a su hora."_t, tonnes(e.a), where) : put_in("Llegan {} a {} con {} de retraso."_t, tonnes(e.a), where, span_of(int(e.b)));
        case war::What::kNoEngine: return put_in("Un tren no sale de {}: no quedan locomotoras."_t, where);
        case war::What::kNoCoal: return put_in("Un tren no sale de {}: faltan {} de carbón."_t, where, tonnes(e.a));
        case war::What::kNothingToLoad: return put_in("Un tren no sale de {}: no hay nada que cargar."_t, where);
        case war::What::kNoWay: return put_in("Un tren no sale de {}: no hay vía libre hasta su destino."_t, where);
        case war::What::kSkipped: return put_in("En {} se pierde un tren del horario."_t, where);
        case war::What::kHalted: return put_in("Un tren se queda parado cerca de {}: la vía está cortada y no hay otra."_t, where);
        case war::What::kTurnedBack: return put_in("Un tren con {} da la vuelta cerca de {}: su destino ya no es nuestro."_t, tonnes(e.a), where);
        case war::What::kBroughtBack: return put_in("Un tren devuelve {} a {}: no pudo entregarlas."_t, tonnes(e.a), where);
        case war::What::kRerouted: return put_in("Un tren da un rodeo cerca de {} y tardará {} más."_t, where, span_of(int(e.a)));
        case war::What::kResumed: return put_in("Un tren vuelve a andar cerca de {}."_t, where);
        case war::What::kTrainLost: return put_in("El enemigo captura un tren cerca de {} con {}."_t, where, tonnes(e.a));
        case war::What::kLineCut: return put_in("Vía cortada cerca de {}: {} horas de obra."_t, where, e.a);
        case war::What::kLineRepaired: return put_in("Vía reparada cerca de {}."_t, where);
        default: return put_in("Se pierde el depósito de {}, con {} y {} locomotoras."_t, where, tonnes(e.a), e.b);
    }
}
// What the picked hexagon has to do with the railway, then the latest news.
std::string Atlas::rml_war() const {
    if (!engine_) return "";
    std::string h;
    if (pick_ >= 0) {
        for (const war::Train& t : war_.trains) if (t.hex() == pick_) {
            h += put_in("<h3>{}</h3>", t.home ? put_in("Tren de vuelta a {}"_t, depot_name(t.to)) : put_in("Tren de {} a {}"_t, depot_name(t.from), depot_name(t.to)));
            for (int k = 0; k < war::kCargoes; ++k) if (t.load[std::size_t(k)]) h += row(cargo_name(k), tonnes(t.load[std::size_t(k)]));
            if (t.halted) h += "<p class=\"alert\">Parado: no hay vía libre.</p>"_t;
            else if (!t.home) { const int late = war_.hour * 60 + engine_->minutes(t.path, std::size_t(t.at)) - t.done - t.due; h += row("Retraso previsto"_t, late < 60 ? "ninguno"_t : span_of(late)); }
        }
        for (const war::Depot& d : war_.depots) if (d.hex == pick_) {
            h += put_in("<h3>Depósito</h3>{}"_t, row("Locomotoras libres"_t, number(d.engines)));
            for (int k = 0; k < war::kCargoes; ++k) if (d.stock[std::size_t(k)]) h += row(cargo_name(k), tonnes(d.stock[std::size_t(k)]));
            std::string lines; for (const war::Service& s : war_.services) if (s.from == d.id) {
                lines += put_in("<div class=\"line\"><b>{}</b><p class=\"soft\">{}</p><div>", put_in("A {}, {}"_t, depot_name(s.to), tonnes(war::total(s.load))), put_in("Cada {} horas. Próximo: {}"_t, s.every, clock(s.next)));
                const std::string names[3] = {"Primero"_t, "Normal"_t, "Último"_t}; for (int p = 0; p < 3; ++p) lines += put_in("<button class=\"b {}\" a=\"priority {} {}\">{}</button> ", s.priority == p ? "on" : "", s.id, p, names[p]);
                lines += "</div></div>";
            }
            if (!lines.empty()) h += put_in("<h3>Horario</h3>{}"_t, lines);
        }
        bool broken = false; for (const war::Break& b : war_.breaks) if (b.link / 6 == pick_ || map_.next(b.link / 6, b.link % 6) == pick_) { h += put_in("<p class=\"alert\">Vía cortada aquí: faltan {} horas de obra.</p>"_t, b.hours); broken = true; }
        if (map_.rail[std::size_t(pick_)] && !broken) h += "<p><button class=\"b\" a=\"cut\">Cortar la vía aquí (prueba)</button></p>"_t;
    }
    if (war_.log.empty()) return h + "<h3>Trenes</h3><p>Ponlos en marcha arriba. Salen con su horario y andan por las vías de verdad.</p><p class=\"soft\">Cantidades y horarios de prueba.</p>"_t;
    h += "<h3>Lo último</h3>"_t; int n = 0;
    for (auto e = war_.log.rbegin(); e != war_.log.rend() && n < 9; ++e, ++n) h += put_in("<button class=\"news\" a=\"place {}\"><small>{}</small>{}</button>", e->hex, clock(e->hour), tell(*e));
    return h + "<p class=\"soft\">Cantidades y horarios de prueba.</p>"_t;
}
}  // namespace syl
