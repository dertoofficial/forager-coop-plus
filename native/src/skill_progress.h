#pragma once

#include "cooprules.h"
#include <filesystem>
#include <fstream>
#include <utility>
#include <vector>

namespace coop::skills {

struct PersonalXp {
    double level=0, xp=0, cap=0, pending=0;
    bool Valid() const {
        return level>=1 && level<=1000000 && std::floor(level)==level &&
               xp>=0 && xp<=1e12 && cap>0 && cap<=1e12 && pending>=0 && pending<=1e12;
    }
    bool operator==(const PersonalXp& o) const {
        return level==o.level && xp==o.xp && cap==o.cap && pending==o.pending;
    }
};
struct State {
    uint32_t earned = 0;   // skill points ever got: one per shared level-up
    uint32_t learned = 0;  // skills bought with them
    std::vector<int8_t> skills;  // global.skillUnlocked as it is, one value per skill
    PersonalXp personal;
    bool operator==(const State& o) const {
        return earned == o.earned && learned == o.learned && skills == o.skills && personal==o.personal;
    }
};

// Forager 4.1.9 Classic starts each quadrant at its root. A new guest loads
// the host's world first, so personal progression must explicitly replace it.
constexpr size_t kClassicSkills = 64;
inline State FirstVisit(double hostLevel, bool shareLevel, bool shareTree) {
    State state;
    if (shareLevel) state.earned = rules::PointsEarned(hostLevel);
    else state.personal = {1, 0, 80, 0};
    if (!shareTree) {
        state.skills.assign(kClassicSkills, -1);
        for (size_t root = 0; root < kClassicSkills; root += 16) state.skills[root] = 1;
    }
    return state;
}

inline bool ValidTree(const std::vector<int8_t>& tree) {
    return !tree.empty() && std::all_of(tree.begin(), tree.end(), [](int8_t value) {
        return value == -1 || value == 1 || value == 2;
    });
}

constexpr int kMaxSkills = 512;

inline bool Decode(const uint8_t* data, size_t size, State* state) {
    if (size < 10) return false;
    uint16_t count = 0;
    memcpy(&state->earned, data, 4);
    memcpy(&state->learned, data + 4, 4);
    memcpy(&count, data + 8, 2);
    if (count > kMaxSkills || state->earned > 1000000 || state->learned > kMaxSkills) return false;
    state->personal = {};
    const size_t base=10+static_cast<size_t>(count);
    if (size==base+sizeof(PersonalXp)) {
        memcpy(&state->personal,data+base,sizeof(PersonalXp));
        if (!state->personal.Valid() || rules::PointsEarned(state->personal.level)>state->earned) return false;
    } else if (size!=base) return false;
    state->skills.assign(data + 10, data + 10 + count);
    return ValidTree(state->skills);
}

// Validate both files before the host admits the guest or sends party data.
// Missing XP is valid for older versions. An empty tree means a first visit.
inline bool ReadProgress(const std::filesystem::path& path, const std::filesystem::path& xpPath,
                         bool sharedLevel, size_t treeSize, State* result) {
    if (path.empty() || xpPath.empty()) return false;
    std::error_code ec;
    const bool returning = std::filesystem::exists(path,ec);
    if (ec) return false;
    State state;
    if (returning) {
        // An unreadable file must never be treated as a new visit and overwritten.
        std::ifstream file(path,std::ios::binary | std::ios::ate);
        const std::streamoff length = file.tellg();
        if (!file || length < 10 || length > 10 + kMaxSkills + static_cast<int>(sizeof(PersonalXp))) return false;
        std::vector<uint8_t> bytes(static_cast<size_t>(length));
        file.seekg(0);
        if (!file.read(reinterpret_cast<char*>(bytes.data()),bytes.size()) ||
            !Decode(bytes.data(),bytes.size(),&state) || state.skills.size()!=treeSize) return false;
    }
    // A lone XP file is evidence of a returning player, not a fresh slot.
    if (!returning || !sharedLevel) {
        if (std::filesystem::exists(xpPath,ec)) {
            if (!returning) return false;
            std::ifstream xp(xpPath,std::ios::binary);
            PersonalXp saved;
            if (!xp.read(reinterpret_cast<char*>(&saved),sizeof(saved)) || xp.peek()!=EOF ||
                !saved.Valid() || rules::PointsEarned(saved.level)>state.earned) return false;
            state.personal=saved;
        }
        if (ec) return false;
    }
    *result = std::move(state);
    return true;
}

}  // namespace coop::skills
