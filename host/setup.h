// The set-up running beside the window (launcher.h says what it prints).
#pragma once

#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

struct SDL_Process;

namespace rmenu {

class Setup {
  public:
    explicit Setup(const std::vector<std::string> &command);
    ~Setup();  // stops it
    struct State {
        std::vector<std::string> steps;
        float done = 0;
        bool over = false, ok = false, wrong_copy = false;
        std::string said;  // why it did not work
    };
    State Now();

  private:
    void Read();
    void Line(const std::string &line);
    std::mutex lock_;
    State state_;
    SDL_Process *process_ = nullptr;
    std::thread reader_;
    bool stop_ = false;
};

}  // namespace rmenu
