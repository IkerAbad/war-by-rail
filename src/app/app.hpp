// The game window: which screen is shown, what is selected and what every button does.
#pragma once
#include "../sim/game.hpp"
#include "canvas.hpp"
#include <format>
#include <functional>
#include <set>

namespace syl {

enum class View { kStart, kMap, kChain, kDivisions, kHome, kResearch, kReports, kHelp, kAtlas };
enum class Layer { kSupply, kTroops };
constexpr int kRailTool = 100;

struct Camera { float x = 0, y = 0, k = 1; };              // screen = map * k + (x, y)
struct Train { std::vector<Vec> path; Good good; float delay; int cars; };

// The figures of a unit, the same on the cards of the map and in the panels (pictures.cpp).
std::string men_of(double men); std::string days_of(int d); std::string morale_word(double morale);

class Atlas;
class CanvasElement;                                       // an RML element that draws with a Canvas

class App {
public:
    App(Rml::Context* context, std::string save_file);
    ~App();
    bool load();                                           // the document; false if something is missing
    void update(double now);                               // runs pending actions and animation
    void resized();
    bool animating() const;
    bool quit() const { return quit_; }
    std::function<void()> toggle_fullscreen, retitle;           // the window belongs to main

    void act(const std::string& verb, const std::string& arg);  // same path for clicks, keys and tests
    void key(Rml::Input::KeyIdentifier k);
    void queue(std::string a) { queue_.push_back(std::move(a)); }
    bool dialog_open() const { return !dialog_.empty(); }
    const Game* game() const { return playing_ ? &g_ : nullptr; }
    bool playing() const { return playing_; }

    // called by the elements and the document listener
    void draw(CanvasElement& e, Canvas& c, Rml::Vector2f size);
    void on_event(Rml::Event& e);

private:
    friend class CanvasElement;
    // state changes
    void new_game(Side s, int dif); void leave(); void autosave(); void choose_language(Language l); void label_fixed(); std::string language_file() const; void end_week(); void select_zone(int z); void click_zone(int z);
    void done(const Work* w); void toast(std::string t); void open_dialog(std::string rml, bool wide = false); void close_dialog();
    void begin_attack(int z, std::set<int> ids); void show_attack(); void show_dilemma(); void show_incident(int id); void show_report(); void show_end(); void show_unit(int id);
    void refresh(); void set(const char* id, const std::string& rml); void redraw(const char* id);
    std::vector<int> mine() const; std::vector<int> can_attack(int z) const;
    // camera
    void home_camera(); void zoom(float f, Vec at); void clamp_camera(); Vec to_map(Vec s) const; int zone_at(Vec s) const; int edge_at(Vec s) const;
    Rml::Vector2f map_size() const;
    // pictures
    void draw_map(Canvas& c, Rml::Vector2f size); void draw_trains(Canvas& c); void draw_links(Canvas& c, Rml::Element& e); void draw_poster(Canvas& c, Rml::Vector2f size);
    // screens, as RML text
    std::string rml_start() const, rml_header() const, rml_nav() const, rml_left() const, rml_right() const, rml_works() const, rml_chain() const, rml_divisions() const, rml_home() const, rml_research() const, rml_reports() const, rml_help() const;
    std::string rml_zone() const, rml_edge() const, rml_site(const Site& s) const, rml_unit(const Unit& u) const, rml_battle(const Battle& b, bool ours) const, rml_toll(const std::vector<Toll>& t) const, incident_title(const Incident& i) const, incident_brief(const Incident& i) const;
    const Incident* incident(int id) const; Point spot(const Incident& i) const; int incident_at(Vec s) const; struct Hit { float x0, y0, x1, y1; int edge = -1; }; const Hit* hit_at(Vec s) const; bool marked_on_map(const Incident& i) const; float mark_radius(const Incident& i) const; float symbol_size() const;

    Rml::Context* ctx_; Rml::ElementDocument* doc_ = nullptr; std::string save_file_;
    std::unique_ptr<Rml::EventListener> listener_;
    std::map<std::string, std::string> shown_;             // last RML of each panel
    Game g_; bool playing_ = false, quit_ = false; std::optional<Game> saved_; bool confirm_new_ = false;
    Forecast f_; Balance b_{};
    View view_ = View::kStart; Layer layer_ = Layer::kSupply;
    int zone_ = -1, edge_ = -1, hover_ = -1, tool_ = -1, from_ = -1; std::set<int> marked_;
    int design_ = 0, design_zone_ = -1; Template draft_; bool has_draft_ = false;
    int target_ = -1; std::set<int> attackers_; bool keep_front_ = true; Plan plan_ = kPlainAttack; int inset_ = 0; bool report_ = false;  // report_: the weekly report is open
    Side start_side_ = kRepublic; int start_dif_ = 0;
    Camera cam_; bool cam_ready_ = false; bool dragging_ = false, moved_ = false; Vec press_; Camera press_cam_;
    std::vector<Train> trains_; double now_ = 0, trains_start_ = 0, toast_until_ = 0, start_time_ = 0;
    std::string dialog_; std::vector<std::string> queue_; Rml::Element* tip_for_ = nullptr;
    std::unique_ptr<Atlas> atlas_;                         // only while the big map is open
    std::vector<std::vector<Vec>> shapes_; std::vector<std::vector<int>> triangles_;
    std::vector<Hit> hits_;                                // what is drawn over the railways of the map, in its window: the last one is on top
};

class CanvasElement : public Rml::Element {
public:
    RMLUI_RTTI_DeclareWithParent(CanvasElement, Rml::Element)
    explicit CanvasElement(const Rml::String& tag) : Rml::Element(tag) {}
    void invalidate() { dirty_ = true; }
    static App* app;
protected:
    void OnRender() override;
    void OnResize() override { dirty_ = true; }
private:
    Canvas canvas_; bool dirty_ = true;
};

// Puts values into a text; it may have been translated, so the pattern is only known at run time.
template <class... A> std::string put_in(std::string_view pattern, const A&... a) { return std::vformat(pattern, std::make_format_args(a...)); }

// text helpers shared by the screens
std::string esc(std::string_view s);
std::string lower(std::string_view s);                     // Spanish, first letters and accents used in the data
std::string upper(std::string_view s);                     // the same the other way: RmlUi's text-transform leaves accented letters small
std::string plural(long n, std::string_view one, std::string_view many);
std::string hex(std::uint32_t rgb);
std::string date(int week);
std::uint32_t site_color(Building k, Good product);
char good_icon(Good g); char site_icon(Building k);
enum class Health { kGood, kWarn, kBad };
Health health(const Unit& u); Health health(double v, double low = 35, double mid = 60);
const char* css(Health h);
// The colours of the two sides. They are written here and nowhere else: to change a side, change its line.
struct SideLook { std::uint32_t plate, ink, low; };         // its own colour, and the letters and the low figures written on it
constexpr SideLook kSideLook[2] = {{0x9a2f22, 0xfbf5e2, 0xffd873}, {0x34506a, 0xfbf5e2, 0xffd873}};   // as in Side
constexpr std::uint32_t kSideColor[2] = {kSideLook[0].plate, kSideLook[1].plate};
}  // namespace syl
