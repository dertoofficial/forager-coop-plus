// Writing files that must not be left half-written (saves, a guest's character): the data goes to a temporary file
// next to the target, which then replaces it in one step.
#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <vector>

namespace coop::files {

bool IsCompleteCinder(const uint8_t* data, size_t size);
// World and zone files may be valid containers without a player. Guest saves require a CHAR chunk.
bool HasCharacter(const uint8_t* data, size_t size);

// Read a complete, bounded copy of one world file into memory.
bool ReadCinder(const std::filesystem::path& path, size_t limit, std::vector<uint8_t>& data);

// Creates the parent folders, writes `data` and replaces `path` with it. False on failure.
bool WriteAtomic(const std::filesystem::path& path, const uint8_t* data, size_t size);

}  // namespace coop::files
