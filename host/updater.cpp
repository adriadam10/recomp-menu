#include "updater.h"

#include <SDL3/SDL.h>

#include <atomic>
#include <cstdlib>
#include <mutex>
#include <thread>
#include <vector>

namespace rmenu {

using Step = UpdateState::Step;

struct Updater::Work {
    Config config;
    std::mutex lock;
    UpdateState state;
    std::string tag;
    std::atomic<bool> stop = false;
    std::thread thread;

    // Runs the program; each line it prints goes to line(). True if it ended well.
    bool Run(std::vector<std::string> words, const std::function<void(const std::string &)> &line) {
        words.insert(words.begin(), config.program);
        words.insert(words.end(), {"--at", config.at, "--name", config.name});
        std::vector<const char *> argv;
        for (const std::string &w : words) argv.push_back(w.c_str());
        argv.push_back(nullptr);
        SDL_Process *p = SDL_CreateProcess(argv.data(), true);
        if (!p) {
            line(std::string("error ") + SDL_GetError());
            return false;
        }
        SDL_IOStream *out = SDL_GetProcessOutput(p);
        std::string pending;
        char buf[1024];
        while (!stop) {
            const size_t n = SDL_ReadIO(out, buf, sizeof buf);
            pending.append(buf, n);
            for (size_t end; (end = pending.find('\n')) != std::string::npos; pending.erase(0, end + 1)) {
                std::string l = pending.substr(0, end);
                if (!l.empty() && l.back() == '\r') l.pop_back();
                if (config.log && !l.starts_with("progress ")) config.log(l);
                line(l);
            }
            if (!n && SDL_GetIOStatus(out) != SDL_IO_STATUS_NOT_READY) break;
            if (!n) SDL_Delay(16);
        }
        if (stop) SDL_KillProcess(p, true);
        int code = -1;
        SDL_WaitProcess(p, true, &code);
        SDL_DestroyProcess(p);
        return code == 0 && !stop;
    }

    std::vector<std::string> From(const char *command) const { return {command, "--repo", config.repo, "--package", config.package}; }

    void Fail(const std::string &why) {
        std::lock_guard<std::mutex> hold(lock);
        state.step = Step::Failed, state.error = why;
    }

    void Look() {
        Run({"clean"}, [](const std::string &) {});
        std::vector<std::string> words = From("check");
        words.insert(words.end(), {"--version", config.version});
        // (Without a network there is no news, and that is none for the player: only the log says so.)
        Run(words, [this](const std::string &line) {
            if (!line.starts_with("update ")) return;
            const size_t end = line.find(' ', 7);
            std::lock_guard<std::mutex> hold(lock);
            tag = line.substr(7, end - 7);
            state.version = tag.substr(tag.starts_with('v'));
            state.installable = line.ends_with(" 1");
            state.step = Step::Available;
        });
    }

    void Download() {
        std::vector<std::string> words = From("fetch");
        words.insert(words.end(), {"--tag", tag});
        if (!config.has.empty()) words.insert(words.end(), {"--has", config.has});
        bool ready = false;
        std::string why = "the download stopped";
        Run(words, [&](const std::string &line) {
            if (line.starts_with("progress ")) {
                char *total = nullptr;
                const double done = std::strtod(line.c_str() + 9, &total), all = std::strtod(total, nullptr);
                std::lock_guard<std::mutex> hold(lock);
                state.done = all > 0 ? static_cast<float>(done / all) : 0;
            } else if (line.starts_with("error ")) {
                why = line.substr(6);
            } else if (line.starts_with("ready ")) {
                ready = true;
            }
        });
        if (!ready) return Fail(why);
        std::lock_guard<std::mutex> hold(lock);
        state.step = Step::Ready;
    }

    void Start(void (Work::*what)()) {
        if (thread.joinable()) thread.join();
        thread = std::thread([this, what] { (this->*what)(); });
    }
};

Updater::Updater(Config config) : work_(std::make_unique<Work>()) { work_->config = std::move(config); }

Updater::~Updater() {
    work_->stop = true;
    if (work_->thread.joinable()) work_->thread.join();
}

UpdateState Updater::Now() const {
    std::lock_guard<std::mutex> hold(work_->lock);
    return work_->state;
}

void Updater::Look() { work_->Start(&Work::Look); }

void Updater::Download() {
    {
        std::lock_guard<std::mutex> hold(work_->lock);
        UpdateState &s = work_->state;
        if (!s.installable || (s.step != Step::Available && s.step != Step::Failed)) return;
        s.step = Step::Downloading, s.done = 0, s.error.clear();
    }
    work_->Start(&Work::Download);
}

bool Updater::Install() {
    if (Now().step != Step::Ready) return false;
    std::vector<std::string> words{"install"};
    if (!work_->config.keep.empty()) words.insert(words.end(), {"--keep", work_->config.keep});
    std::string why = "it stopped";
    const bool done = work_->Run(words, [&why](const std::string &line) {
        if (line.starts_with("error ")) why = line.substr(6);
    });
    if (!done) work_->Fail(why);
    return done;
}

}  // namespace rmenu
