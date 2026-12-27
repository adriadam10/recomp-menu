#include "update_rows.h"

#include "words.h"

namespace rmenu {

std::vector<Row> UpdateRows(Menu &menu, const UpdateState &state, const UpdateActions &actions) {
    using Step = UpdateState::Step;
    Row row;
    switch (state.step) {
    case Step::None: return {};
    case Step::Downloading: {
        const std::string far = state.done < 1 ? std::to_string(static_cast<int>(state.done * 100)) + " %" : T("Unpacking");
        // (An action that does nothing, not what cannot be chosen: it keeps the player on it, to install it next.)
        return {Action("update", T("Downloading {}", state.version) + ": " + far, [] {})};
    }
    case Step::Ready: {
        const std::string install = T("Install {}", state.version);
        const std::string before =
            actions.before.empty() ? T("The program restarts, and may take some minutes to get the game ready again. Your saves stay as they are.") : actions.before;
        row = Action("update", install, [&menu, install, before, act = actions.install] { menu.Ask({install, before, install, "", false, act}); });
        break;
    }
    default:
        if (state.installable) {
            row = Action("update", T("Update to {}", state.version), actions.download, state.step == Step::Failed ? T("It did not work: {}", state.error) : "");
        } else {
            row = Action("update", T("{} is out", state.version), actions.open_page, T("This folder cannot be written to, so it cannot update itself."));
            row.value = "GitHub";  // where it is taken from
        }
    }
    row.news = true;
    return {row};
}

Row UpdateSwitch(bool on, std::function<void(int)> pick) {
    return Toggle("check_updates", T("Check for new versions"), on, std::move(pick),
                  T("At each start, it asks GitHub for the latest version. Nothing else is sent."));
}

}  // namespace rmenu
