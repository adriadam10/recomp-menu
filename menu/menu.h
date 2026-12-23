// The screens of a recomp's launcher and of its pause menu, drawn with the kit: the home list with Play on top, the pages
// of rows (settings, saves, files), getting the game ready, and the questions and notices over them. The same class
// draws both: Mode::Home over the recomp's own background, Mode::Paused over the game's last frame.
//
// Pure, like the kit: no SDL, no files. A recomp gives it a Look and a function that builds a page from its id, called
// every frame, so that a page always shows the state as it is now:
//
//     rmenu::Menu menu(look, rmenu::Menu::Mode::Paused);
//     menu.pages = [&](const std::string &id) {
//         rmenu::Page p;
//         if (id.empty()) p.rows = {rmenu::Action("play", T("Resume"), [&] { ... }), rmenu::Link("settings", T("Settings"))};
//         ...
//         return p;
//     };
//     each frame: ui.BeginFrame(...); menu.Draw(ui); ui.EndFrame();
//
// The texts are given already in the player's language (words.h).
#pragma once

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "../kit/kit.h"

namespace rmenu {

// 0xAARRGGBB
struct Colours {
    uint32_t ground_from = 0xFF101216, ground_to = 0xFF1C2028;  // the background, from the top left to the bottom right
    uint32_t surface = 0xFF252A34;                              // cards, and what has the focus
    uint32_t raised = 0xFF3A4150;                               // the tracks of sliders and switches
    uint32_t text = 0xFFF2F4F8, muted = 0xFFA9B0BD;
    uint32_t accent = 0xFF5CB8FF, on_accent = 0xFF10151C;
};
kit::Theme MakeTheme(const Colours &c);

struct Look {
    std::string title, subtitle;  // the game's name, and a line under it
    std::string version;          // "my-recomp 1.1.0", at the foot
    Colours colours;
    // The recomp's drawings, in stage units (kit.h): what is behind the home (over the background colours) and the game's
    // mark, `size` across with its top left at x, y. Left out: only the colours, and the title alone.
    std::function<void(kit::Ui &)> backdrop;
    std::function<void(kit::Ui &, float x, float y, float size)> mark;
};

struct Row {
    enum class Kind : uint8_t { Action, Link, Info, Toggle, Choice, Range, Section };
    Kind kind = Kind::Action;
    std::string id, label, value;
    std::string note;  // shown at the foot of the page while the row has the focus
    std::vector<std::string> options;
    int at = 0;  // Choice: the option; Toggle: 0 or 1
    float number = 0, min = 0, max = 100, step = 1;
    std::string unit;
    std::function<void()> act;        // Action; Link: when it opens (may be empty)
    std::function<void(int)> pick;    // Choice, Toggle
    std::function<void(float)> move;  // Range
    // changed with |=, or by the makers below
    bool news = false, destructive = false, enabled = true;
    bool gap = false;  // in the home list: set apart from the one above
};
Row Action(std::string id, std::string label, std::function<void()> act, std::string note = "");
Row Link(std::string page, std::string label, std::string value = "");  // opens that page
Row Info(std::string id, std::string label, std::string value, std::string note = "");
Row Toggle(std::string id, std::string label, bool on, std::function<void(int)> pick, std::string note = "");
Row Choice(std::string id, std::string label, std::vector<std::string> options, int at, std::function<void(int)> pick, std::string note = "");
Row Range(std::string id, std::string label, float number, float min, float max, float step, std::function<void(float)> move, std::string note = "");
Row Section(std::string label);  // "": only a gap
Row Apart(Row r);  // the same row with gap set

struct Page {
    std::string title;
    std::string text;  // a paragraph under the title (home: under the game's name)
    std::vector<Row> rows;
    std::string status;  // the foot's line, when no row has a note
    uint32_t status_dot = 0;  // its colour (0: no dot)
};

// Getting the game ready: what it has done, what it is doing and how far it is.
struct Progress {
    std::string title, text, foot;
    std::vector<std::string> steps;  // begun so far: all done but the last
    float done = 0;                  // 0..1
};

struct Question {
    std::string title, text;
    std::string yes, no;  // `no` closes it and is what Back does
    bool destructive = false;
    std::function<void()> act;
};

class Menu {
  public:
    enum class Mode : uint8_t { Home, Paused };
    Menu(Look look, Mode mode);

    std::function<Page(const std::string &id)> pages;  // "": the home list, its first row the big button
    std::function<void()> on_back;                     // Back on the home list (Paused: goes on playing)
    std::optional<Progress> progress;                  // shown instead of the pages while it is set
    std::function<void()> on_stop;                     // Back while there is progress, once the player says yes

    void Open(const std::string &page);  // on top of the one shown
    void Back();
    void Home();  // back to the list, the focus on its first row
    const std::string &Current() const { return levels_.back().page; }
    bool AtHome() const { return levels_.size() == 1; }
    void Ask(Question q);
    void Say(const std::string &text);  // a notice for some seconds

    Look look;
    void Draw(kit::Ui &ui);  // between BeginFrame and EndFrame

  private:
    struct Level {
        std::string page;
        kit::FocusMemo left;  // where the focus was when another page was opened over it
    };
    void Ground(kit::Ui &ui, bool list);
    void DrawHome(kit::Ui &ui, const Page &p);
    void DrawRows(kit::Ui &ui, const Page &p);
    void DrawProgress(kit::Ui &ui, const Progress &p);
    void Foot(kit::Ui &ui, const std::string &text, uint32_t dot);
    void Take(const kit::Reply &reply, const Row &row);
    void OneRow(kit::Ui &ui, const Row &row, bool first, float x0, float *y, float x1);

    Mode mode_;
    std::vector<Level> levels_{Level{}};
    std::optional<Question> asked_;
    std::vector<std::string> said_;
    std::vector<std::function<void()>> todo_;  // what the player asked for in this frame, done once it is drawn
    kit::Ui *ui_ = nullptr;  // while Draw runs
    bool refocus_ = false, returned_ = false;
};

}  // namespace rmenu
