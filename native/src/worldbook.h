// Local sidecar only. Never reinterpret game saves as records or send this file to peers.
#pragma once

#include "cooprules.h"
#include "files.h"

#include <fstream>
#include <iomanip>
#include <limits>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace coop::book {

struct Change {
    uint32_t id;
    int item, delta;
    // When replaying a withdrawal after disconnect, never debit items that were earned
    // after the last save and consequently are already absent from the restored bag.
    int remaining = 0;
};
struct Drop {
    int item, count;
    float x, y;
};
struct Player {
    std::set<int> artifacts;
    // Only a guest who actually loaded the world can miss a chest.
    bool visited = false;
    std::set<int> missed;
    std::vector<Change> pending;
    double wallet = 0;
    // A prepared receipt is committed only if the corresponding character file actually replaced the old one.
    uint32_t through = 0;
    uint64_t fingerprint = 0;
    void Recover(uint64_t saved) {
        if (through && saved == fingerprint) {
            pending.erase(std::remove_if(pending.begin(), pending.end(),
                [&](const Change& c) { return c.id <= through; }), pending.end());
        }
        through = 0;
        fingerprint = 0;
    }
};

inline uint64_t Fingerprint(const std::vector<uint8_t>& data) {
    uint64_t hash = 14695981039346656037ULL;
    for (const auto byte : data) hash = (hash ^ byte) * 1099511628211ULL;
    return hash;
}

inline bool ValidKey(const std::string& name) {
    return !name.empty() && name.size() <= 40 &&
        name.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_-") == std::string::npos;
}
inline bool ValidDrop(const Drop& d) {
    return rules::ValidStack(d.item, d.count) && std::fabs(d.x) <= 100000 && std::fabs(d.y) <= 100000;
}

struct State {
    uint8_t options = rules::kDefaults;
    uint32_t serial = 0;
    std::map<std::string, Player> players;
    std::map<uint32_t, Drop> drops;

    bool Reward(int item, const std::set<std::string>& online) {
        if (!rules::ValidStack(item, 1)) return false;
        for (auto& [name, p] : players) {
            const bool here = online.count(name) != 0;
            if (!here && !p.visited) continue;
            if (p.artifacts.insert(item).second && !here) p.missed.insert(item);
        }
        return true;
    }
    // Empty player key stands for the local host, whose inventory is edited synchronously.
    uint32_t Move(const std::string& from, const std::string& to, int item, int amount, int remaining = 0) {
        if (!rules::ValidStack(item, amount) || serial >= 0x7fffffff || remaining < 0 ||
            remaining > rules::kMaxAmount - amount) return 0;
        if (!from.empty() && (from == to || !players.count(from) || players.at(from).pending.size() >= 1024)) return 0;
        if (!to.empty() && (!players.count(to) || players.at(to).pending.size() >= 1024)) return 0;
        ++serial;
        if (!from.empty()) players.at(from).pending.push_back({serial, item, -amount, remaining});
        if (!to.empty()) players.at(to).pending.push_back({serial, item, amount});
        return serial;
    }

    std::string Encode() const {
        std::ostringstream out;
        out << std::setprecision(17) << "FCP14 2 " << unsigned(options) << " " << serial << " "
            << players.size() << " " << drops.size() << "\n";
        for (const auto& [name, p] : players) {
            out << name << " " << p.wallet << " " << p.through << " " << p.fingerprint << " "
                << p.artifacts.size() << " " << p.pending.size() << " " << p.visited << "\n";
            for (int item : p.artifacts) out << item << " " << p.missed.count(item) << "\n";
            for (const auto& c : p.pending) out << c.id << " " << c.item << " " << c.delta << " " << c.remaining << "\n";
        }
        for (const auto& [id, d] : drops)
            out << id << " " << d.item << " " << d.count << " " << d.x << " " << d.y << "\n";
        out << "END\n";
        return out.str();
    }

    static bool Decode(std::istream& in, State& result) {
        State next;
        std::string tag;
        unsigned version, mask, playerCount, dropCount;
        if (!(in >> tag >> version >> mask >> next.serial >> playerCount >> dropCount) ||
            tag != "FCP14" || (version != 1 && version != 2) || mask > rules::kAll || next.serial > 0x7fffffff ||
            playerCount > 4096 || dropCount > 2048) return false;
        next.options = static_cast<uint8_t>(mask);
        for (unsigned i = 0; i < playerCount; ++i) {
            std::string name;
            unsigned awards, changes;
            Player p;
            if (!(in >> name >> p.wallet >> p.through >> p.fingerprint >> awards >> changes) ||
                !ValidKey(name) || next.players.count(name) || !(p.wallet >= 0 && p.wallet <= 1e9) ||
                p.through > next.serial || awards > rules::kMaxItems || changes > 1024) return false;
            // v1 recorded entitlements but no presence information. Restore them silently.
            p.visited = true;
            if (version >= 2 && !(in >> p.visited)) return false;
            for (unsigned a = 0; a < awards; ++a) {
                int item;
                if (!(in >> item) || !rules::ValidStack(item, 1) || !p.artifacts.insert(item).second) return false;
                bool missed = false;
                if (version >= 2 && !(in >> missed)) return false;
                if (missed) p.missed.insert(item);
            }
            uint32_t previous = 0;
            for (unsigned j = 0; j < changes; ++j) {
                Change c{};
                if (!(in >> c.id >> c.item >> c.delta >> c.remaining) || c.id <= previous || c.id > next.serial ||
                    c.remaining < 0 || c.remaining > rules::kMaxAmount ||
                    !rules::ValidStack(c.item, 1) || !c.delta || c.delta < -rules::kMaxAmount ||
                    c.delta > rules::kMaxAmount) return false;
                previous = c.id;
                p.pending.push_back(c);
            }
            next.players.emplace(name, std::move(p));
        }
        for (unsigned i = 0; i < dropCount; ++i) {
            uint32_t id;
            Drop d{};
            if (!(in >> id >> d.item >> d.count >> d.x >> d.y) || !id || id > next.serial ||
                !ValidDrop(d) || !next.drops.emplace(id, d).second) return false;
        }
        if (!(in >> tag) || tag != "END" || !(in >> std::ws).eof()) return false;
        result = std::move(next);
        return true;
    }
};

class Store {
    std::filesystem::path file;
    State current;
    bool ready = false;
public:
    bool Load(const std::filesystem::path& path) {
        *this = Store{};
        if (path.empty()) return false;
        file = path;
        std::error_code ec;
        if (!std::filesystem::exists(path, ec)) return ready = !ec;
        if (ec || std::filesystem::file_size(path, ec) > 8 * 1024 * 1024 || ec) return false;
        std::ifstream in(path, std::ios::binary);
        if (!State::Decode(in, current)) return false;
        in.clear();
        in.seekg(0);
        std::string tag;
        unsigned version;
        if (!(in >> tag >> version)) return false;
        in.close();
        if (version == 1) {
            auto backup = path;
            backup += L".v1.bak";
            std::filesystem::copy_file(path,backup,std::filesystem::copy_options::skip_existing,ec);
            if (ec) return false;
        }
        return ready = true;
    }
    const State& Get() const { return current; }
    bool Ready() const { return ready; }
    bool Commit(State next) {
        if (!ready || next.players.size() > 4096 || next.drops.size() > 2048) return false;
        const auto text = next.Encode();
        if (text.size() > 8 * 1024 * 1024 ||
            !files::WriteAtomic(file, reinterpret_cast<const uint8_t*>(text.data()), text.size())) return false;
        current = std::move(next);
        return true;
    }
};
}  // namespace coop::book
