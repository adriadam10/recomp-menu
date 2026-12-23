#include "setup.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstdlib>

namespace rmenu {

Setup::Setup(const std::vector<std::string> &command) {
    std::vector<const char *> argv;
    for (const std::string &w : command) argv.push_back(w.c_str());
    argv.push_back(nullptr);
    process_ = SDL_CreateProcess(argv.data(), true);
    if (process_) {
        reader_ = std::thread([this] { Read(); });
    } else {
        state_.over = true;
        state_.said = std::string(command.empty() ? "" : command[0] + ": ") + SDL_GetError();
    }
}

Setup::~Setup() {
    {
        std::lock_guard<std::mutex> hold(lock_);
        stop_ = true;
    }
    if (reader_.joinable()) reader_.join();
    if (process_) SDL_DestroyProcess(process_);
}

Setup::State Setup::Now() {
    std::lock_guard<std::mutex> hold(lock_);
    return state_;
}

void Setup::Line(const std::string &line) {
    std::lock_guard<std::mutex> hold(lock_);
    if (line.starts_with("progress ")) {
        char *text = nullptr;
        state_.done = std::clamp(std::strtof(line.c_str() + 9, &text), 0.0f, 1.0f);
        const std::string step = *text ? text + 1 : "";
        if (!step.empty() && state_.done < 1 && std::find(state_.steps.begin(), state_.steps.end(), step) == state_.steps.end())
            state_.steps.push_back(step);
    } else if (line.starts_with("wrong-input ")) {
        const size_t id = line.find(' ', 12);
        state_.wrong_copy = true;
        state_.said = id == std::string::npos ? "" : line.substr(id + 1);
    } else if (!line.empty()) {
        state_.said += (state_.said.empty() ? "" : "\n") + line;
    }
}

void Setup::Read() {
    SDL_IOStream *out = SDL_GetProcessOutput(process_);
    std::string pending;
    char buf[1024];
    for (bool wanted = true; wanted;) {
        const size_t n = SDL_ReadIO(out, buf, sizeof buf);
        pending.append(buf, n);
        for (size_t end; (end = pending.find('\n')) != std::string::npos; pending.erase(0, end + 1)) {
            std::string line = pending.substr(0, end);
            if (!line.empty() && line.back() == '\r') line.pop_back();
            Line(line);
        }
        if (!n && SDL_GetIOStatus(out) != SDL_IO_STATUS_NOT_READY) break;
        if (!n) SDL_Delay(16);
        std::lock_guard<std::mutex> hold(lock_);
        wanted = !stop_;
        if (!wanted) SDL_KillProcess(process_, true);
    }
    if (!pending.empty()) Line(pending);
    int code = -1;
    SDL_WaitProcess(process_, true, &code);
    std::lock_guard<std::mutex> hold(lock_);
    state_.over = true, state_.ok = code == 0 && !stop_;
}

}  // namespace rmenu
