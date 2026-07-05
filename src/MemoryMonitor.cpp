#include "MemoryMonitor.h"

#include "Utils.h"

#include <string>

namespace {

unsigned long parseMeminfoValue(const std::string& line) {
  const auto colonPos = line.find(':');
  if (colonPos == std::string::npos) {
    return 0;
  }

  std::string valuePart = line.substr(colonPos + 1);
  unsigned long value = 0;
  for (char ch : valuePart) {
    if (ch >= '0' && ch <= '9') {
      value = value * 10UL + static_cast<unsigned long>(ch - '0');
    } else if (value > 0) {
      break;
    }
  }

  return value;
}

}  // namespace

bool MemoryMonitor::update() {
  const auto lines = Utils::readFileLines("/proc/meminfo");
  if (!lines) {
    return false;
  }

  unsigned long memTotal = 0;
  unsigned long memFree = 0;
  unsigned long memAvailable = 0;
  bool hasTotal = false;
  bool hasFree = false;
  bool hasAvailable = false;

  for (const std::string& line : *lines) {
    if (line.rfind("MemTotal:", 0) == 0) {
      memTotal = parseMeminfoValue(line);
      hasTotal = true;
    } else if (line.rfind("MemFree:", 0) == 0) {
      memFree = parseMeminfoValue(line);
      hasFree = true;
    } else if (line.rfind("MemAvailable:", 0) == 0) {
      memAvailable = parseMeminfoValue(line);
      hasAvailable = true;
    }
  }

  if (!hasTotal) {
    return false;
  }

  info_.totalKb = memTotal;

  if (hasAvailable) {
    info_.freeKb = memAvailable;
    info_.usedKb = (memTotal > memAvailable) ? (memTotal - memAvailable) : 0;
  } else if (hasFree) {
    info_.freeKb = memFree;
    info_.usedKb = (memTotal > memFree) ? (memTotal - memFree) : 0;
  } else {
    info_.freeKb = 0;
    info_.usedKb = memTotal;
  }

  info_.valid = true;
  return true;
}

const MemoryInfo& MemoryMonitor::getInfo() const {
  return info_;
}
