#pragma once

#include <cctype>
#include <string>

namespace coop::character {

constexpr size_t kMaxName = 32;

inline std::string SafeName(const std::string& name) {
    std::string safe;
    for (const char c : name) {
        const bool allowed = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                             (c >= '0' && c <= '9') || c == '-' || c == '_';
        if (allowed) safe.push_back(c);
        if (safe.size() == kMaxName) break;
    }
    return safe.empty() ? "guest" : safe;
}

inline std::string FileKey(const std::string& name) {
    std::string key = SafeName(name);
    for (char& c : key) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    const char* const devices[] = {"con", "prn", "aux", "nul", "com1", "com2", "com3", "com4", "com5",
                                  "com6", "com7", "com8", "com9", "lpt1", "lpt2", "lpt3", "lpt4",
                                  "lpt5", "lpt6", "lpt7", "lpt8", "lpt9"};
    for (const char* device : devices) {
        if (key == device) return "_" + key;
    }
    return key;
}

template<class IsTaken>
std::string AvailableName(const std::string& requested, IsTaken keyTaken) {
    const std::string base = SafeName(requested);
    std::string name = base;
    for (unsigned n = 2; keyTaken(FileKey(name)); ++n) {
        const std::string suffix = "_" + std::to_string(n);
        name = base.substr(0, kMaxName - suffix.size()) + suffix;
    }
    return name;
}
}  // namespace coop::character
