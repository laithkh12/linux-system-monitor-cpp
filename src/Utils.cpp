#include "Utils.h"

#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

#ifdef __linux__
#include <sys/select.h>
#include <termios.h>
#include <unistd.h>
#endif

namespace {

#ifdef __linux__
termios g_originalTermios{};
bool g_termiosSaved = false;
#endif

}  // namespace

namespace Utils {

std::optional<std::vector<std::string>> readFileLines(const std::string& path) {
  std::ifstream file(path);
  if (!file.is_open()) {
    return std::nullopt;
  }

  std::vector<std::string> lines;
  std::string line;
  while (std::getline(file, line)) {
    lines.push_back(line);
  }

  if (file.bad()) {
    return std::nullopt;
  }

  return lines;
}

std::optional<std::string> readFile(const std::string& path) {
  std::ifstream file(path);
  if (!file.is_open()) {
    return std::nullopt;
  }

  std::ostringstream buffer;
  buffer << file.rdbuf();

  if (file.bad()) {
    return std::nullopt;
  }

  return buffer.str();
}

void clearScreen() {
  std::cout << "\033[2J\033[1;1H" << std::flush;
}

std::string formatUptime(double seconds) {
  if (seconds < 0.0) {
    return "N/A";
  }

  const auto totalSeconds = static_cast<unsigned long long>(seconds);
  const unsigned long long days = totalSeconds / 86400ULL;
  const unsigned long long hours = (totalSeconds % 86400ULL) / 3600ULL;
  const unsigned long long minutes = (totalSeconds % 3600ULL) / 60ULL;
  const unsigned long long secs = totalSeconds % 60ULL;

  std::ostringstream oss;
  if (days > 0) {
    oss << days << "d " << hours << "h " << minutes << "m " << secs << "s";
  } else if (hours > 0) {
    oss << hours << "h " << minutes << "m " << secs << "s";
  } else if (minutes > 0) {
    oss << minutes << "m " << secs << "s";
  } else {
    oss << secs << "s";
  }

  return oss.str();
}

std::string formatMemory(unsigned long kb) {
  std::ostringstream oss;
  oss << std::fixed << std::setprecision(1);

  if (kb >= 1024UL * 1024UL) {
    oss << static_cast<double>(kb) / (1024.0 * 1024.0) << " GB";
  } else {
    oss << static_cast<double>(kb) / 1024.0 << " MB";
  }

  return oss.str();
}

std::string formatProcessState(char state) {
  switch (state) {
    case 'R':
      return "Running";
    case 'S':
      return "Sleeping";
    case 'D':
      return "Disk Sleep";
    case 'Z':
      return "Zombie";
    case 'T':
      return "Stopped";
    case 't':
      return "Traced";
    case 'X':
      return "Dead";
    case 'I':
      return "Idle";
    default:
      return std::string(1, state);
  }
}

bool enableRawMode() {
#ifdef __linux__
  if (!isatty(STDIN_FILENO)) {
    return false;
  }

  if (tcgetattr(STDIN_FILENO, &g_originalTermios) != 0) {
    return false;
  }

  g_termiosSaved = true;

  termios raw = g_originalTermios;
  raw.c_lflag &= static_cast<tcflag_t>(~(ICANON | ECHO));
  raw.c_cc[VMIN] = 0;
  raw.c_cc[VTIME] = 0;

  if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) != 0) {
    g_termiosSaved = false;
    return false;
  }

  return true;
#else
  return false;
#endif
}

void disableRawMode() {
#ifdef __linux__
  if (g_termiosSaved) {
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &g_originalTermios);
    g_termiosSaved = false;
  }
#endif
}

bool kbhit() {
#ifdef __linux__
  if (!isatty(STDIN_FILENO)) {
    return false;
  }

  fd_set readfds;
  FD_ZERO(&readfds);
  FD_SET(STDIN_FILENO, &readfds);

  timeval timeout{};
  timeout.tv_sec = 0;
  timeout.tv_usec = 0;

  const int result = select(STDIN_FILENO + 1, &readfds, nullptr, nullptr, &timeout);
  return result > 0 && FD_ISSET(STDIN_FILENO, &readfds);
#else
  return false;
#endif
}

}  // namespace Utils
