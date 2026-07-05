#pragma once

#include "CpuMonitor.h"
#include "MemoryMonitor.h"
#include "MonitorSnapshot.h"
#include "ProcessMonitor.h"

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <thread>

class SystemMonitor {
public:
  SystemMonitor();
  ~SystemMonitor();

  // Main refresh loop. Blocks until user presses 'q' or 'Q'.
  void run();

private:
  void collectorLoop();
  double readUptime() const;
  MonitorSnapshot collectSnapshot();
  void render(const MonitorSnapshot& snapshot) const;
  void printHeader(double uptime) const;
  void printCpuSection(double cpuPercent) const;
  void printMemorySection(const MemoryInfo& memory) const;
  void printProcessSection(const std::vector<ProcessInfo>& processes) const;
  void printFooter(const MonitorSnapshot& snapshot) const;

  CpuMonitor cpuMonitor_;
  MemoryMonitor memoryMonitor_;
  ProcessMonitor processMonitor_;

  std::mutex snapshotMutex_;
  std::condition_variable snapshotReady_;
  MonitorSnapshot latestSnapshot_;
  bool hasSnapshot_ = false;

  std::thread collectorThread_;
  std::atomic<bool> stop_{false};

  bool rawModeEnabled_ = false;
};
