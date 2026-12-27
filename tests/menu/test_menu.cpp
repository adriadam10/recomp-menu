// The menu without a window: its words, its files (recomplauncher.json, the settings) and its screens, driven through the
// kit's input with a clock of our own; then each screen as a picture against golden/.
// Usage: test_menu GOLDEN_DIR OUT_DIR   (UPDATE_GOLDEN=1 rewrites the pictures: tests/update_golden.py)
#include <cstdio>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <string>

#include "golden.h"
#include "menu/ini.h"
#include "menu/json.h"
#include "menu/manifest.h"
#include "menu/menu.h"
#include "menu/settings_page.h"
#include "menu/mods.h"
#include "menu/update_rows.h"
#include "menu/words.h"
#include "raster.h"

using namespace rmenu;
using kit::Bit;
using kit::Pad;

static int g_fails = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            g_fails++;                                                  \
        }                                                               \
    } while (0)

static std::string g_here, g_out;

static std::string ReadFile(const std::string &path) {
    std::ifstream f(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(f), {});
}

static void test_words() {
    static const Phrase own[] = {{"Example {}", "Ejemplo {}", "Exemple {}", "Beispiel {}", "Esempio {}"}};
    AddPhrases(own);
    SetLang(LangFromCode("es_ES"));
    CHECK(T("Settings") == "Ajustes" && T("not a phrase") == "not a phrase" && T("Example {}", "1.1") == "Ejemplo 1.1");
    // every phrase has its five languages: one written with four would show the English of a short table as nothing
    for (Lang l : {Lang::Es, Lang::Fr, Lang::De, Lang::It}) {
        SetLang(l);
        CHECK(T("Getting the game ready") != "Getting the game ready");
        CHECK(!T("Nothing here that can be chosen").empty());
    }
    SetLang(Lang::Es);
    std::tm t{};
    t.tm_year = 126, t.tm_mon = 2, t.tm_mday = 1, t.tm_hour = 0, t.tm_min = 5, t.tm_isdst = -1;
    const long long now = std::mktime(&t);
    CHECK(When(now - 60, now) == "hoy, 0:04");
    CHECK(When(now - 600, now) == "ayer, 23:55");
    CHECK(When(now - 86400 * 2, now) == "27/02/2026, 0:05");
    SetLang(LangFromCode("pt"));
    CHECK(CurrentLang() == Lang::En);
}

static void test_files() {
    Json j;
    std::string error;
    CHECK(ParseJson(R"({"a": [1, -2.5e1, true, null], "b": "\u00e9\n\ud83d\ude00"})", &j, &error));
    CHECK(j["a"].items.size() == 4 && j["a"].items[1].Num() == -25 && j["b"].Str() == "é\n😀" && j["none"].type == Json::Null);
    for (const char *bad : {"", "{", "{\"a\" 1}", "[1,]", "\"open", "[1] 2", "{\"a\": nope}"}) CHECK(!ParseJson(bad, &j, &error) && !error.empty());
    CHECK(!ParseJson("{\n\"a\": ?}", &j, &error) || error.starts_with("line 2"));

    Manifest m;
    CHECK(LoadManifest(g_here + "/../manifest.json", &m, &error));
    CHECK(m.inputs.size() == 1 && m.inputs[0].extensions.size() == 2 && m.settings.size() == 4);

    const std::string path = g_out + "/settings.ini";
    std::ofstream(path) << "# mine\r\nunknown = 7\nw=1280\nh=960\n";
    Ini ini(path);
    CHECK(ini.Get("unknown") == "7" && ini.Get("volume", "x") == "x");
    int told = 0;
    const auto page = [&] { return SettingsPage(m, ini, [&] { told++; }); };
    Page p = page();
    CHECK(p.rows.size() == 6);  // four settings and two groups
    CHECK(p.rows[2].kind == Row::Kind::Toggle && p.rows[3].kind == Row::Kind::Choice && p.rows[3].at == 1);
    CHECK(p.rows[5].kind == Row::Kind::Range && p.rows[5].number == 100);
    p.rows[3].pick(0), p.rows[2].pick(1), p.rows[5].move(40);
    CHECK(told == 3 && ReadFile(path) == "# mine\nunknown = 7\nw=640\nh=480\nfullscreen=1\nvolume=40\n");
    CHECK(page().rows[3].at == 0);
    // a value that is none of the options is shown as it is, and leaving it alone keeps it
    ini.Set("w", "800");
    p = page();
    CHECK(p.rows[3].at == 2 && p.rows[3].options.back() == "800");
    p.rows[3].pick(2);
    CHECK(told == 3 && ini.Get("w") == "800");
}

static void test_update_rows() {
    SetLang(Lang::Es);
    Menu menu(Look{}, Menu::Mode::Home);
    using Step = UpdateState::Step;
    int downloads = 0, pages = 0;
    const UpdateActions act{[&] { downloads++; }, [] {}, [&] { pages++; }, ""};
    UpdateState s;
    CHECK(UpdateRows(menu, s, act).empty());
    s.step = Step::Available, s.version = "1.2.0";
    Row row = UpdateRows(menu, s, act).at(0);
    CHECK(row.label == "Ha salido la 1.2.0" && row.value == "GitHub" && row.news && !row.note.empty());
    row.act();
    CHECK(pages == 1);
    s.installable = true;
    row = UpdateRows(menu, s, act).at(0);
    CHECK(row.label == "Actualizar a la 1.2.0" && row.note.empty());
    row.act();
    CHECK(downloads == 1);
    s.step = Step::Downloading, s.done = 0.429f;
    CHECK(UpdateRows(menu, s, act).at(0).label == "Descargando la 1.2.0: 42 %");
    s.done = 1;
    CHECK(UpdateRows(menu, s, act).at(0).label == "Descargando la 1.2.0: Descomprimiendo");
    s.step = Step::Failed, s.error = "why";
    CHECK(UpdateRows(menu, s, act).at(0).note == "No ha funcionado: why");
    s.step = Step::Ready;
    CHECK(UpdateRows(menu, s, act).at(0).label == "Instalar la 1.2.0");
}

static std::string ModFolder(std::vector<std::string> names) {
    const std::string folder = g_out + "/mods";
    std::filesystem::remove_all(folder);
    std::filesystem::remove(g_out + "/mods.txt");
    for (const std::string &name : names) std::filesystem::create_directories(folder + "/" + name);
    return folder;
}

static void test_mods() {
    const std::string folder = ModFolder({"b", "a", "c d", ".git"}), file = g_out + "/mods.txt";
    std::ofstream(folder + "/readme.txt") << "not a mod";
    const auto names = [](const std::vector<Mod> &mods) {
        std::string all;
        for (const Mod &m : mods) all += (m.on ? "+" : "-") + m.name + " ";
        return all;
    };
    CHECK(names(ModList(folder, file, true).All()) == "+c d +b +a ");
    ModList list(folder, file);
    CHECK(names(list.All()) == "+a +b +c d " && !std::filesystem::exists(file));  // looking writes nothing
    CHECK(list.Turn("b", false) && list.Raise("c d") && names(list.All()) == "+a +c d -b ");
    CHECK(list.Raise("a") && names(list.All()) == "+a +c d -b ");  // the first stays
    CHECK(list.Paths().size() == 2 && std::filesystem::path(list.Paths()[1]) == std::filesystem::path(folder + "/c d"));
    CHECK(names(ModList(folder, file, true).All()) == "+a +c d -b ");  // kept, whatever the first order was
    // one that goes and comes back keeps its place, and while it is not there it is not in the way
    std::filesystem::remove(folder + "/a");
    std::filesystem::create_directories(folder + "/0 new");
    ModList again(folder, file);
    CHECK(names(again.All()) == "+c d -b +0 new " && again.Raise("b") && names(again.All()) == "-b +c d +0 new ");
    std::filesystem::create_directories(folder + "/a");
    CHECK(names(ModList(folder, file).All()) == "+a -b +c d +0 new ");
    CHECK(!list.Turn("nothing", true) && !ModList(folder, g_out + "/no/such/mods.txt").Turn("a", false));
    CHECK(ModList(g_out + "/none", g_out + "/none.txt").All().empty());
}

// ---- the screens
static Look ExampleLook() {
    Look l;
    l.title = "Example", l.subtitle = "Recompiled for PC", l.version = "example-recomp 1.1.0";
    l.colours = {0xFF120C08, 0xFF2C1E14, 0xFF33261C, 0xFF4A3B2E, 0xFFF6EDE2, 0xFFBDAE9C, 0xFFDCA443, 0xFF2A1C13};
    l.backdrop = [](kit::Ui &ui) { ui.Disc(ui.W() - 300, 640, 300, 0xFF35261A); };
    l.mark = [](kit::Ui &ui, float x, float y, float size) { ui.RectFill(x, y, x + size, y + size, 0xFFDCA443, 24); };
    return l;
}

struct Stage {
    int w = 960, h = 540;
    Menu *menu = nullptr;
    kit::Ui ui;
    kit::FontSet *fonts = nullptr;
    std::vector<uint32_t> presses;  // a frame each, a second apart; then the one that is drawn
    uint64_t now = 100000;
};
static void Setup(void *user) {
    Stage &s = *static_cast<Stage *>(user);
    kit::FontSpec f;
    f.scale = kit::FitStage(static_cast<float>(s.w), static_cast<float>(s.h)).scale, f.atlas = ImGui::GetIO().Fonts;
    s.ui.SetFonts(s.fonts = kit::BuildFonts(f));
}
static void Draw(void *user) {
    Stage &s = *static_cast<Stage *>(user);
    const auto frame = [&](ImDrawList *dl, uint32_t pressed) {
        kit::Input in;
        in.pad_present = true, in.pressed = in.held = pressed, in.now_ms = s.now += 1000;
        s.ui.BeginFrame(dl, static_cast<float>(s.w), static_cast<float>(s.h), in);
        s.menu->Draw(s.ui);
        s.ui.EndFrame();
    };
    std::vector<uint32_t> presses;
    presses.swap(s.presses);
    if (!presses.empty()) presses.insert(presses.begin(), {0, 0});
    for (size_t i = 0; i < presses.size(); i++)
        for (const uint32_t p : {presses[i], 0u, 0u}) {
            ImDrawList scratch(ImGui::GetDrawListSharedData());
            scratch._ResetForNewFrame();
            scratch.PushTextureID(ImGui::GetIO().Fonts->TexID);
            scratch.PushClipRectFullScreen();
            frame(&scratch, p);
        }
    frame(ImGui::GetBackgroundDrawList(), 0);
}
static uitest::Image Shoot(Menu &menu, std::vector<Pad> presses = {}, int w = 960, int h = 540) {
    Stage s;
    s.w = w, s.h = h, s.menu = &menu, s.ui.theme = MakeTheme(menu.look.colours);
    for (const Pad p : presses) s.presses.push_back(Bit(p));
    const uitest::Image img = uitest::render_frame(w, h, IM_COL32(120, 150, 190, 255), Draw, &s, Setup);
    kit::FreeFonts(s.fonts);
    return img;
}

struct Example {
    Menu menu;
    Manifest manifest;
    Ini ini{g_out + "/example.ini"};
    std::string did;
    UpdateState update;
    std::unique_ptr<ModList> mods;
    explicit Example(Menu::Mode mode) : menu(ExampleLook(), mode) {
        std::string error;
        LoadManifest(g_here + "/../manifest.json", &manifest, &error);
        menu.pages = [this, mode](const std::string &id) {
            Page p;
            if (id == "settings") return SettingsPage(manifest, ini);
            if (IsModsPage(id)) return ModsPage(id, *mods, menu, {"A folder for each mod.", {}, [] {}});
            if (!id.empty()) {
                p.title = id;
                for (int i = 0; i < 30; i++) p.rows.push_back(Action("r" + std::to_string(i), "Row " + std::to_string(i), [this, i] { did += "r" + std::to_string(i); }));
                return p;
            }
            p.title = T("Paused");
            p.rows = {Action("play", T(mode == Menu::Mode::Home ? "Play" : "Resume"), [this] { did += "play "; }), Link("settings", T("Settings")),
                      Link("long", T("Saves"), "today, 18:42"),
                      Apart(Action("quit", T("Quit"), [this] { menu.Ask({T("Are you sure?"), "It ends.", T("Quit"), "", true, [this] { did += "quit "; }}); }))};
            for (Row &row : UpdateRows(menu, update, {[] {}, [] {}, [] {}, ""})) p.rows.insert(p.rows.begin() + 1, std::move(row));
            p.status = T("The game is ready"), p.status_dot = 0xFF3DD68C;
            return p;
        };
        menu.on_back = [this] { did += "back "; };
    }
};

static void test_screens() {
    std::filesystem::remove(g_out + "/example.ini");
    using P = std::vector<Pad>;
    {
        Example e(Menu::Mode::Home);
        Shoot(e.menu, P{Pad::Accept});
        CHECK(e.did == "play ");  // the big button has the focus from the start
        e.did.clear();
        Shoot(e.menu, P{Pad::Back});
        CHECK(e.did == "back ");
        e.did.clear();
        Shoot(e.menu, P{Pad::Down, Pad::Accept, Pad::Down, Pad::Right});
        CHECK(e.menu.Current() == "settings" && e.ini.Get("fullscreen") == "1");  // a switch, with the stick to the right
        Shoot(e.menu, P{Pad::Right});
        CHECK(e.ini.Get("language") == "5");  // a new Ui: the focus on the first row; right takes the next option
        Shoot(e.menu, P{Pad::Accept, Pad::Up, Pad::Accept});
        CHECK(e.ini.Get("language") == "1");  // and A, the list
        Shoot(e.menu, P{Pad::Down, Pad::Down, Pad::Down, Pad::Left});
        CHECK(e.ini.Get("volume") == "90");
        Shoot(e.menu, P{Pad::Back});
        CHECK(e.menu.AtHome());
    }
    {  // back on the page it came from, the focus is where it was
        Example e(Menu::Mode::Paused);
        Shoot(e.menu, P{Pad::Down, Pad::Down, Pad::Accept, Pad::Down, Pad::Back, Pad::Accept});
        CHECK(e.menu.Current() == "long");
        Shoot(e.menu, P(29, Pad::Down));
        Shoot(e.menu, P{Pad::Accept});
        CHECK(e.did == "r0");
    }
    {  // the player's mods: the switch, and a mod raised twice, the focus going with it
        Example e(Menu::Mode::Home);
        e.mods = std::make_unique<ModList>(ModFolder({"a", "b", "c"}), g_out + "/mods.txt");
        e.menu.Open("mods");
        Shoot(e.menu, P{Pad::Down, Pad::Accept});
        CHECK(!e.mods->All()[1].on);
        e.menu.Open("mods:order");
        Shoot(e.menu, P{Pad::Down, Pad::Down, Pad::Accept, Pad::Accept});
        CHECK(e.mods->All()[0].name == "c" && e.mods->All()[2].name == "b");
    }
    {  // a question: Back is no, its button is yes
        Example e(Menu::Mode::Paused);
        const P quit{Pad::Down, Pad::Down, Pad::Down, Pad::Accept};
        P no = quit, yes = quit;
        no.push_back(Pad::Accept), yes.push_back(Pad::Up), yes.push_back(Pad::Accept);  // it starts on Cancel
        Shoot(e.menu, no);
        CHECK(e.did.empty() && e.menu.AtHome());
        Shoot(e.menu, yes);
        CHECK(e.did == "quit ");
    }
    {  // the set-up is not left by accident
        Example e(Menu::Mode::Home);
        int stopped = 0;
        e.menu.on_stop = [&] { stopped++; };
        e.menu.progress = Progress{"Getting ready", "", "", {"One"}, 0.2f};
        Shoot(e.menu, P{Pad::Back, Pad::Back});
        CHECK(stopped == 0);
        Shoot(e.menu, P{Pad::Back, Pad::Up, Pad::Accept});
        CHECK(stopped == 1);
    }
}

static void test_pictures(const std::string &golden) {
    std::filesystem::remove(g_out + "/example.ini");
    uitest::GoldenOptions opt;
    opt.tolerance = 8;
    const auto check = [&](const std::string &name, const uitest::Image &img) {
        if (!uitest::golden_check(golden, g_out, name, img, opt)) g_fails++;
    };
    using P = std::vector<Pad>;
    SetLang(Lang::Es);
    Example home(Menu::Mode::Home), paused(Menu::Mode::Paused);
    check("home", Shoot(home.menu));
    check("paused", Shoot(paused.menu));
    check("paused_tall", Shoot(paused.menu, {}, 400, 480));  // two screens, one over the other
    paused.menu.Open("settings");
    check("settings_paused", Shoot(paused.menu));
    paused.menu.Home();
    check("question", Shoot(paused.menu, P{Pad::Down, Pad::Down, Pad::Down, Pad::Accept}));
    home.menu.Open("settings");
    check("settings", Shoot(home.menu));
    check("choice", Shoot(home.menu, P{Pad::Accept}));
    home.menu.Home();
    home.menu.Open("long");
    check("long", Shoot(home.menu, P(12, Pad::Down)));
    home.menu.on_stop = [] {};
    home.menu.progress = Progress{T("Getting the game ready"), T("A few minutes, only the first time. It is done on your PC, from your copy."),
                                  T("You can leave it working"), {"Copiar los archivos del juego", "Traducir el código", "Compilar"}, 0.62f};
    check("progress", Shoot(home.menu));

    Example mods(Menu::Mode::Home);
    mods.mods = std::make_unique<ModList>(ModFolder({"Better faces", "Spanish voices", "Wide screens"}), g_out + "/mods.txt");
    mods.mods->Turn("Wide screens", false);
    mods.menu.Open("mods");
    check("mods", Shoot(mods.menu));
    mods.menu.Open("mods:order");
    check("mods_order", Shoot(mods.menu, P{Pad::Down}));

    using Step = UpdateState::Step;
    Example news(Menu::Mode::Home);
    news.update = {Step::Available, "1.2.0", 0, "", false};
    check("update_page", Shoot(news.menu, P{Pad::Down}));  // (its folder cannot be written to)
    news.update.installable = true;
    check("update_available", Shoot(news.menu));
    news.update.step = Step::Downloading, news.update.done = 0.42f;
    check("update_downloading", Shoot(news.menu, P{Pad::Down}));
    news.update.step = Step::Failed, news.update.error = "the download has another SHA-256";
    check("update_failed", Shoot(news.menu, P{Pad::Down}));
    news.update.step = Step::Ready;
    check("update_question", Shoot(news.menu, P{Pad::Down, Pad::Accept}));
}

int main(int argc, char **argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: %s GOLDEN_DIR OUT_DIR\n", argv[0]);
        return 2;
    }
    g_here = argv[1], g_out = argv[2];
    test_words();
    test_files();
    test_update_rows();
    test_mods();
    test_screens();
    test_pictures(argv[1]);
    std::printf(g_fails ? "FAILED %d checks\n" : "ok\n", g_fails);
    return g_fails != 0;
}
