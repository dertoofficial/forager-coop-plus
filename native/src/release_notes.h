#pragma once

#include <algorithm>
#include <filesystem>
#include <string>

#include "files.h"

namespace coop::notes {

// The tagged build and a local build of the same version share one receipt.
inline std::string Version(std::string build) {
    const auto plus = build.find("-plus-");
    if (plus != std::string::npos) build.erase(0, plus + 6);
    if (build.empty() || build.size() > 96 ||
        (build.rfind("dev.",0) != 0 && (build.front() < '0' || build.front() > '9')) ||
        build.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789.-+") != std::string::npos)
        return {};
    return build;
}

inline std::filesystem::path Receipt(const std::filesystem::path& local, const std::string& version) {
    if (local.empty() || version.empty()) return {};
    return local / "ForagerCoopPlus" / "updates" / ("seen-" + version + ".txt");
}

class Announcement {
public:
    static constexpr uint64_t duration = 10500;
    void Begin(const std::filesystem::path& file, uint64_t now) {
        if (started_) return;
        started_ = true;
        file_ = file;
        std::error_code error;
        finished_ = file_.empty() || std::filesystem::is_regular_file(file_, error);
        start_ = now;
    }

    double Opacity(uint64_t now) {
        if (!started_ || finished_) return 0;
        const uint64_t elapsed = now - start_;
        if (elapsed >= duration) {
            finished_ = true;
            return 0;
        }
        const double fade = (std::min)({1., elapsed / 250., (duration - elapsed) / 550.});
        return fade * fade * (3 - 2 * fade);
    }

    // Called after the first fully visible frame. A disk failure should not
    // hammer the file system on every draw or affect the game save.
    bool Displayed() {
        if (!started_ || finished_ || recorded_) return true;
        recorded_ = true;
        constexpr uint8_t seen[] = {'1','\n'};
        return files::WriteAtomic(file_, seen, sizeof(seen));
    }

    void Dismiss() {
        if (started_) Displayed();
        finished_ = started_ = true;
    }

    bool Started() const { return started_; }

private:
    std::filesystem::path file_;
    uint64_t start_ = 0;
    bool started_ = false;
    bool finished_ = false;
    bool recorded_ = false;
};
}  // namespace coop::notes
