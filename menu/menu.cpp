#include "menu.h"

#include <algorithm>
#include <cmath>

#include "words.h"

namespace rmenu {
using kit::Pad;
using kit::Reply;
using kit::Ui;
using kit::Weight;
namespace {

constexpr float kLeft = 96;           // where everything starts
constexpr float kRowsRight = 1180;    // where the rows end
constexpr float kListRight = kLeft + 596;
constexpr float kFoot = 84;           // the foot's line, from the bottom
constexpr const char *kQuestion = "question";

std::string Percent(float f) { return std::to_string(static_cast<int>(std::floor(std::clamp(f, 0.0f, 1.0f) * 100))) + " %"; }

}  // namespace

kit::Theme MakeTheme(const Colours &c) {
    kit::Theme t(kit::Scheme::Dark, kit::Contrast::Normal);
    kit::Palette &p = t.pal;
    p.background = c.ground_from, p.surface = c.surface, p.surface_alt = c.surface, p.modal = c.surface, p.toast = c.surface;
    p.focus_fill = c.surface, p.accent = c.accent, p.accent_soft = c.raised, p.on_accent = c.on_accent, p.bar = c.accent;
    p.text = c.text, p.text_muted = c.muted, p.track = c.raised;
    t.m.ring_gradient = 0;
    return t;
}

Row Action(std::string id, std::string label, std::function<void()> act, std::string note) {
    Row r;
    r.kind = Row::Kind::Action, r.id = std::move(id), r.label = std::move(label), r.act = std::move(act), r.note = std::move(note);
    return r;
}
Row Link(std::string page, std::string label, std::string value) {
    Row r;
    r.kind = Row::Kind::Link, r.id = std::move(page), r.label = std::move(label), r.value = std::move(value);
    return r;
}
Row Info(std::string id, std::string label, std::string value, std::string note) {
    Row r;
    r.kind = Row::Kind::Info, r.id = std::move(id), r.label = std::move(label), r.value = std::move(value), r.note = std::move(note);
    return r;
}
Row Toggle(std::string id, std::string label, bool on, std::function<void(int)> pick, std::string note) {
    Row r;
    r.kind = Row::Kind::Toggle, r.id = std::move(id), r.label = std::move(label), r.at = on, r.pick = std::move(pick), r.note = std::move(note);
    return r;
}
Row Choice(std::string id, std::string label, std::vector<std::string> options, int at, std::function<void(int)> pick, std::string note) {
    Row r;
    r.kind = Row::Kind::Choice, r.id = std::move(id), r.label = std::move(label), r.options = std::move(options), r.at = at;
    r.pick = std::move(pick), r.note = std::move(note);
    return r;
}
Row Range(std::string id, std::string label, float number, float min, float max, float step, std::function<void(float)> move, std::string note) {
    Row r;
    r.kind = Row::Kind::Range, r.id = std::move(id), r.label = std::move(label), r.number = number, r.min = min, r.max = max, r.step = step;
    r.move = std::move(move), r.note = std::move(note);
    return r;
}
Row Section(std::string label) {
    Row r;
    r.kind = Row::Kind::Section, r.label = std::move(label);
    return r;
}
Row Apart(Row r) {
    r.gap = true;
    return r;
}

Menu::Menu(Look l, Mode mode) : look(std::move(l)), mode_(mode) {}

void Menu::Open(const std::string &page) {
    if (ui_) levels_.back().left = ui_->Remember();
    levels_.push_back({page, {}});
}

void Menu::Back() {
    if (progress) {
        if (on_stop) Ask({T("Stop getting the game ready?"), T("It will have to start from the beginning."), T("Stop"), T("Go on"), false, on_stop});
    } else if (levels_.size() > 1) {
        levels_.pop_back();
        returned_ = true;  // (with the next frame: the kit gives the focus only to what is drawn in it)
    } else if (on_back) {
        on_back();
    }
}

void Menu::Home() {
    levels_.assign(1, Level{});
    refocus_ = true;
}

void Menu::Ask(Question q) { asked_ = std::move(q); }
void Menu::Say(const std::string &text) { said_.push_back(text); }

void Menu::Ground(Ui &ui, bool list) {
    const float w = ui.W(), h = ui.H();
    if (mode_ == Mode::Home) {
        ui.RectGradient(0, 0, w, h, look.colours.ground_from, look.colours.ground_to, 0);
        if (look.backdrop) look.backdrop(ui);
        return;
    }
    ui.RectFill(0, 0, w, h, look.colours.ground_from, 0, .55f);
    ui.RectFill(0, 0, list ? 820 : kRowsRight + 60, h, look.colours.ground_from, 0, .80f);
}

void Menu::Foot(Ui &ui, const std::string &text, uint32_t dot) {
    const kit::Palette &p = ui.theme.pal;
    const float em = 25, y = ui.H() - kFoot, version = ui.TextWidth(Weight::Regular, em, look.version);
    const bool home = mode_ == Mode::Home;
    if (home) ui.Text(Weight::Regular, em, ui.W() - kLeft - version, y, p.text_muted, look.version);
    if (text.empty()) return;
    const float x = dot ? kLeft + 30 : kLeft, room = (home ? ui.W() - kLeft - version - 40 : kRowsRight) - x;
    if (dot) ui.Disc(kLeft + 8, y + 18, 8, dot);
    const float lines = static_cast<float>(ui.Lines(Weight::Regular, em, text, room).size());
    ui.TextWrap(Weight::Regular, em, x, y - (lines - 1) * 34, p.text_muted, text, room, 34);  // it grows upwards
}

void Menu::Take(const Reply &reply, const Row &row) {
    if (!reply.activated || !row.enabled) return;
    if (row.kind == Row::Kind::Link) todo_.push_back([this, page = row.id] { Open(page); });
    if (row.act) todo_.push_back(row.act);
}

void Menu::DrawHome(Ui &ui, const Page &p) {
    const kit::Palette &pal = ui.theme.pal;
    Ground(ui, true);
    float y = 120;
    if (mode_ == Mode::Home) {
        const float x = look.mark ? kLeft + 146 : kLeft;
        if (look.mark) look.mark(ui, kLeft, y, 116);
        ui.Text(Weight::SemiBold, 54, x, y + 4, pal.text, look.title);
        ui.Text(Weight::Regular, 28, x + 2, y + 72, pal.text_muted, look.subtitle);
        y = 300;
    } else {
        ui.Text(Weight::SemiBold, 50, kLeft, y, pal.text, p.title);
        y = 230;
    }
    if (!p.text.empty()) y += ui.TextWrap(Weight::Regular, 29, kLeft, y, pal.text_muted, p.text, 1000, 42) + 34;
    std::string note;
    for (size_t i = 0; i < p.rows.size(); i++) {
        const Row &row = p.rows[i];
        if (i == 0) {  // the one thing most players came for
            kit::ButtonSpec b;
            b.id = row.id, b.icon = row.kind == Row::Kind::Action && row.id == "play" ? "play" : "", b.label = row.label;
            b.kind = kit::ButtonKind::Primary, b.height = 104, b.em = 38, b.min_width = 420, b.pad = 52, b.is_default = true, b.enabled = row.enabled;
            const Reply r = ui.Button(b, kLeft, y);
            if (r.focused) note = row.note;
            Take(r, row);
            y += 146;
            continue;
        }
        if (row.gap) y += 40;
        const float x0 = kLeft - 24, x1 = kListRight + 24, h = 74;
        const bool still = row.kind == Row::Kind::Info || !row.enabled;
        Reply r;
        if (!still) r = ui.Stop(row.id, {x0, y, x1, y + h});
        if (r.focused) ui.FocusRing(x0, y, x1, y + h, 14, pal.focus_fill);
        else if (!still) ui.HoverFill(row.id, x0, y, x1, y + h, 14);
        const uint32_t colour = still ? pal.text_muted : row.destructive ? pal.bad : row.news ? pal.accent : pal.text;
        const float value = row.value.empty() ? 0 : ui.TextWidth(Weight::Regular, 26, row.value);
        ui.TextFit(Weight::SemiBold, 34, kLeft, y + 14, colour, row.label, kListRight - kLeft - (value > 0 ? value + 24 : 0));
        if (value > 0) ui.Text(Weight::Regular, 26, kListRight - value, y + 20, pal.text_muted, row.value);
        if (r.focused) note = row.note;
        Take(r, row);
        y += 80;
    }
    if (note.empty()) Foot(ui, p.status, p.status_dot);
    else Foot(ui, note, 0);
}

void Menu::OneRow(Ui &ui, const Row &row, bool first, float x0, float *y, float x1) {
    kit::RowSpec s;
    s.id = row.id, s.label = row.label, s.value = row.value, s.enabled = row.enabled, s.destructive = row.destructive, s.is_default = first;
    Reply r;
    switch (row.kind) {
    case Row::Kind::Section: *y += row.label.empty() ? 40 : ui.Section(row.label, x0, *y, x1); return;
    case Row::Kind::Info:
        s.kind = kit::RowKind::Value, s.stop = !row.note.empty(), s.value_colour = ui.theme.pal.text_muted;
        r = ui.Row(s, x0, *y, x1);
        break;
    case Row::Kind::Action:
        s.kind = kit::RowKind::Value, s.value_colour = ui.theme.pal.text_muted;
        r = ui.Row(s, x0, *y, x1);
        break;
    case Row::Kind::Link: s.kind = kit::RowKind::Chevron, r = ui.Row(s, x0, *y, x1); break;
    case Row::Kind::Toggle: {
        bool on = row.at != 0;
        r = ui.ToggleRow(s, &on, x0, *y, x1);
        const bool other = r.focused && ((on && ui.Pressed(Pad::Left)) || (!on && ui.Pressed(Pad::Right)));
        if ((r.changed || other) && row.enabled && row.pick) todo_.push_back([pick = row.pick, to = r.changed ? on : !on] { pick(to); });
        break;
    }
    case Row::Kind::Choice: {  // A opens the list; left and right go to the next one without it
        const int n = static_cast<int>(row.options.size());
        int at = row.at;
        s.value = at >= 0 && at < n ? row.options[static_cast<size_t>(at)] : "";
        s.kind = kit::RowKind::Value;
        r = ui.Row(s, x0, *y, x1);
        const std::string list = "choice:" + row.id;
        if (r.activated && row.enabled && n > 0) {
            kit::ModalSpec m;
            m.id = list, m.title = row.label, m.bottom = T("Cancel");
            for (int i = 0; i < n; i++) m.choices.push_back({row.options[static_cast<size_t>(i)], "", i == at});
            ui.OpenModal(m);
        }
        const kit::ModalResult picked = ui.PollModal(list);
        if (picked.state == kit::ModalResult::Choice) at = picked.index;
        else if (r.focused && row.enabled && n > 0) at = (std::max(at, 0) + (ui.Pressed(Pad::Right) ? 1 : 0) + (ui.Pressed(Pad::Left) ? n - 1 : 0)) % n;
        if (at != row.at && at >= 0 && row.pick) todo_.push_back([pick = row.pick, at] { pick(at); });
        break;
    }
    case Row::Kind::Range: {
        kit::RangeSpec g;
        g.id = row.id, g.label = row.label, g.min = row.min, g.max = row.max, g.step = row.step, g.unit = row.unit, g.enabled = row.enabled;
        float v = row.number;
        r = ui.RangeRow(g, &v, x0, *y, x1);
        if (r.changed && row.move) todo_.push_back([move = row.move, v] { move(v); });
        break;
    }
    }
    if (row.kind == Row::Kind::Action || row.kind == Row::Kind::Link) Take(r, row);
    *y += r.h;
}

void Menu::DrawRows(Ui &ui, const Page &p) {
    const kit::Palette &pal = ui.theme.pal;
    Ground(ui, false);
    // the title goes back when it is pressed: with a mouse there is no other way
    const kit::Rect title{kLeft - 24, 88, kLeft + 60 + ui.TextWidth(Weight::SemiBold, 50, p.title), 172};
    ui.HoverFill("back", title.x0, title.y0, title.x1, title.y1, 14);
    const Reply back = ui.Stop("back", title);
    if (back.focused) ui.FocusRing(title.x0, title.y0, title.x1, title.y1, 14, pal.focus_fill);
    ui.Icon("chevronLeft", kLeft - 10, 113, 34, pal.text_muted, 2.6f);
    ui.Text(Weight::SemiBold, 50, kLeft + 36, 96, pal.text, p.title);
    if (back.activated) todo_.push_back([this] { Back(); });

    std::string note;
    const bool foot = !p.status.empty() || std::any_of(p.rows.begin(), p.rows.end(), [](const Row &r) { return !r.note.empty(); });
    const kit::Rect view{kLeft, 186, kRowsRight, ui.H() - (foot ? 150 : 60)};
    kit::ScrollSpec scroll;
    scroll.fade = 40;
    const float at = ui.BeginScroll("rows:" + Current(), view, scroll), top = view.y0 + 8 - at;
    float y = top;
    if (!p.text.empty()) y += ui.TextWrap(Weight::Regular, 29, kLeft, y, pal.text_muted, p.text, kRowsRight - kLeft, 42) + 24;
    bool first = true;
    for (const Row &row : p.rows) {
        if (!row.note.empty() && ui.Focused(row.id)) note = row.note;
        const bool stops = row.kind != Row::Kind::Section && (row.kind != Row::Kind::Info || !row.note.empty());
        // the scroll bar is at the view's right edge: the rows end before it
        OneRow(ui, row, first && stops, kLeft, &y, kRowsRight - 16);
        first = first && !stops;
    }
    ui.EndScroll(y - top + 24);
    if (note.empty()) Foot(ui, p.status, p.status_dot);
    else Foot(ui, note, 0);
}

void Menu::DrawProgress(Ui &ui, const Progress &p) {
    const kit::Palette &pal = ui.theme.pal;
    Ground(ui, true);
    const float x = look.mark ? kLeft + 146 : kLeft;
    if (look.mark) look.mark(ui, kLeft, 120, 116);
    ui.Text(Weight::SemiBold, 54, x, 124, pal.text, look.title);
    ui.Text(Weight::Regular, 28, x + 2, 192, pal.text_muted, look.subtitle);
    ui.Text(Weight::SemiBold, 42, kLeft, 310, pal.text, p.title);
    ui.TextWrap(Weight::Regular, 29, kLeft, 372, pal.text_muted, p.text, 1040, 42);
    float y = 470;
    for (size_t i = 0; i < p.steps.size(); i++, y += 66) {
        const bool doing = i + 1 == p.steps.size() && p.done < 1;
        if (doing) ui.Spinner(kLeft + 17, y + 17, 34);
        else ui.Icon("check", kLeft, y, 34, pal.good, 3);
        ui.Text(doing ? Weight::SemiBold : Weight::Regular, 31, kLeft + 56, y - 4, doing ? pal.text : pal.text_muted, p.steps[i]);
    }
    y = std::max(700.0f, y + 30);
    const float w = 900, part = w * std::clamp(p.done, 0.0f, 1.0f);
    ui.RectFill(kLeft, y, kLeft + w, y + 16, pal.track, 8);
    if (part > 0) ui.RectFill(kLeft, y, kLeft + std::max(part, 16.0f), y + 16, pal.accent, 8);
    ui.Text(Weight::SemiBold, 29, kLeft + w + 24, y - 12, pal.text, Percent(p.done));
    if (on_stop) {
        kit::ButtonSpec b;
        b.id = "stop", b.label = T("Cancel"), b.kind = kit::ButtonKind::Secondary, b.height = 76, b.min_width = 220, b.is_default = true;
        if (ui.Button(b, kLeft, y + 62).activated) todo_.push_back([this] { Back(); });
    }
    Foot(ui, p.foot, pal.accent);
}

void Menu::Draw(Ui &ui) {
    ui_ = &ui;
    if (refocus_) ui.SetFocus("");
    else if (returned_) ui.Restore(levels_.back().left);
    refocus_ = returned_ = false;
    ui.strings.ok = T("OK"), ui.strings.back = T("Back"), ui.strings.cancel = T("Cancel");
    const Page p = progress || !pages ? Page() : pages(Current());
    if (progress) DrawProgress(ui, *progress);
    else if (AtHome()) DrawHome(ui, p);
    else DrawRows(ui, p);

    // the answer first: a question that is still here without its card is one that has not been put yet
    if (const kit::ModalResult r = ui.PollModal(kQuestion); r.state == kit::ModalResult::Action || r.state == kit::ModalResult::Dismissed) {
        if (asked_ && r.state == kit::ModalResult::Action && asked_->act) todo_.push_back(asked_->act);
        asked_.reset();
    }
    if (asked_ && !ui.ModalOpen(kQuestion)) {
        kit::ModalSpec m;
        m.id = kQuestion, m.title = asked_->title, m.body = asked_->text, m.bottom = asked_->no.empty() ? T("Cancel") : asked_->no;
        m.actions.push_back({asked_->yes, asked_->destructive ? kit::ButtonKind::Danger : kit::ButtonKind::Primary, true, ""});
        ui.OpenModal(m);
    }
    for (const std::string &text : said_) {
        kit::ToastSpec t;
        t.id = "said", t.title = text;
        ui.Toast(t);
    }
    said_.clear();
    if (ui.Pressed(Pad::Back)) todo_.push_back([this] { Back(); });

    std::vector<std::function<void()>> todo;
    todo.swap(todo_);
    for (const auto &act : todo) act();
    ui_ = nullptr;
}

}  // namespace rmenu
