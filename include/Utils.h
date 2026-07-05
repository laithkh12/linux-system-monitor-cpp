#pragma once

#include <optional>
#include <string>
#include <vector>

namespace Utils {

// Read all lines from a file; returns nullopt on failure.
std::optional<std::vector<std::string>> readFileLines(const std::string& path);

// Read entire file contents as a single string.
std::optional<std::string> readFile(const std::string& path);

// Clear the terminal screen and move cursor to top-left.
void clearScreen();

// Format seconds into a human-readable uptime string.
std::string formatUptime(double seconds);

// Format kilobytes into MB or GB.
std::string formatMemory(unsigned long kb);

// Map single-char process state to a readable label.
std::string formatProcessState(char state);

// Terminal raw-mode helpers for non-blocking key input.
// Returns false if setup fails; caller should continue without crashing.
bool enableRawMode();
void disableRawMode();

// Returns true if a key is available on stdin (non-blocking).
bool kbhit();

}  // namespace Utils
