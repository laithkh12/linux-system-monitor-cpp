#include "CpuMonitor.h"

#include "Utils.h"

#include <sstream>
#include <string>

namespace {

bool parseCpuLine(const std::string& line, unsigned long long& idle,
                  unsigned long long& total) {
  if (line.rfind("cpu ", 0) != 0) {
    return false;
  }

  std::istringstream iss(line);
  std::string label;
  unsigned long long user = 0;
  unsigned long long nice = 0;
  unsigned long long system = 0;
  unsigned long long idleTime = 0;
  unsigned long long iowait = 0;
  unsigned long long irq = 0;
  unsigned long long softirq = 0;
  unsigned long long steal = 0;

  iss >> label >> user >> nice >> system >> idleTime >> iowait >> irq >> softirq >>
      steal;

  if (iss.fail()) {
    return false;
  }

  idle = idleTime + iowait;
  total = user + nice + system + idle + irq + softirq + steal;
  return total > 0;
}

}  // namespace

bool CpuMonitor::update() {
  const auto lines = Utils::readFileLines("/proc/stat");
  if (!lines || lines->empty()) {
    return false;
  }

  unsigned long long idle = 0;
  unsigned long long total = 0;
  if (!parseCpuLine((*lines)[0], idle, total)) {
    return false;
  }

  if (hasPreviousSample_) {
    const unsigned long long idleDelta = idle - prevIdle_;
    const unsigned long long totalDelta = total - prevTotal_;

    if (totalDelta > 0) {
      usagePercent_ = 100.0 * (1.0 - static_cast<double>(idleDelta) /
                                        static_cast<double>(totalDelta));
      if (usagePercent_ < 0.0) {
        usagePercent_ = 0.0;
      } else if (usagePercent_ > 100.0) {
        usagePercent_ = 100.0;
      }
    }
  } else {
    hasPreviousSample_ = true;
  }

  prevIdle_ = idle;
  prevTotal_ = total;
  return true;
}

double CpuMonitor::getUsagePercent() const {
  return usagePercent_;
}
