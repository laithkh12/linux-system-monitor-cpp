#pragma once

#include "MemoryMonitor.h"
#include "ProcessMonitor.h"

#include <vector>

struct MonitorSnapshot {
  double cpuPercent = -1.0;
  MemoryInfo memory;
  double uptime = -1.0;
  std::vector<ProcessInfo> topProcesses;
  std::size_t totalPids = 0;
  double processScanMs = 0.0;
};
