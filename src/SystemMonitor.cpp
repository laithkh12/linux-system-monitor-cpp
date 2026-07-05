#include "SystemMonitor.h"

#include "Utils.h"

#include <chrono>
#include <cstdio>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <utility>

namespace {

constexpr std::size_t kTopProcessCount = 20;

}  // namespace

SystemMonitor::SystemMonitor() {
  rawModeEnabled_ = Utils::enableRawMode();
  if (!rawModeEnabled_) {
    std::cerr << "Warning: could not enable raw terminal mode. "
              << "The monitor will still run, but instant quit with 'q' may not work.\n";
  }
}

SystemMonitor::~SystemMonitor() {
  stop_ = true;
  snapshotReady_.notify_all();

  if (collectorThread_.joinable()) {
    collectorThread_.join();
  }

  if (rawModeEnabled_) {
    Utils::disableRawMode();
  }
  std::cout << std::flush;
}

double SystemMonitor::readUptime() const {
  const auto content = Utils::readFile("/proc/uptime");
  if (!content || content->empty()) {
    return -1.0;
  }

  double uptimeSeconds = 0.0;
  std::istringstream iss(*content);
  if (!(iss >> uptimeSeconds)) {
    return -1.0;
  }

  return uptimeSeconds;
}

MonitorSnapshot SystemMonitor::collectSnapshot() {
  MonitorSnapshot snapshot;
  snapshot.cpuPercent = cpuMonitor_.getUsagePercent();
  snapshot.memory = memoryMonitor_.getInfo();
  snapshot.uptime = readUptime();
  snapshot.topProcesses = processMonitor_.getTopProcesses(kTopProcessCount);
  snapshot.totalPids = processMonitor_.getPidCount();
  snapshot.processScanMs = processMonitor_.getLastScanMs();
  return snapshot;
}

void SystemMonitor::collectorLoop() {
  cpuMonitor_.update();
  memoryMonitor_.update();
  processMonitor_.refresh();

  std::this_thread::sleep_for(std::chrono::seconds(1));

  while (!stop_) {
    cpuMonitor_.update();
    memoryMonitor_.update();
    processMonitor_.refresh();

    MonitorSnapshot snapshot = collectSnapshot();

    {
      std::lock_guard<std::mutex> lock(snapshotMutex_);
      latestSnapshot_ = std::move(snapshot);
      hasSnapshot_ = true;
    }
    snapshotReady_.notify_one();

    std::this_thread::sleep_for(std::chrono::seconds(1));
  }
}

void SystemMonitor::printHeader(double uptime) const {
  std::cout << "============================================================\n";
  std::cout << "              Linux System Monitor (C++17)                  \n";
  std::cout << "============================================================\n";
  std::cout << "Uptime: " << Utils::formatUptime(uptime) << "\n\n";
}

void SystemMonitor::printCpuSection(double cpuPercent) const {
  std::cout << "--- CPU ---\n";
  if (cpuPercent >= 0.0) {
    std::cout << std::fixed << std::setprecision(1);
    std::cout << "Usage: " << cpuPercent << "%\n\n";
  } else {
    std::cout << "Usage: N/A\n\n";
  }
}

void SystemMonitor::printMemorySection(const MemoryInfo& memory) const {
  std::cout << "--- Memory ---\n";
  if (memory.valid) {
    std::cout << "Total: " << Utils::formatMemory(memory.totalKb) << "\n";
    std::cout << "Used:  " << Utils::formatMemory(memory.usedKb) << "\n";
    std::cout << "Free:  " << Utils::formatMemory(memory.freeKb) << "\n\n";
  } else {
    std::cout << "Total: N/A\n";
    std::cout << "Used:  N/A\n";
    std::cout << "Free:  N/A\n\n";
  }
}

void SystemMonitor::printProcessSection(const std::vector<ProcessInfo>& processes) const {
  std::cout << "--- Top Processes (by memory) ---\n";
  std::cout << std::left << std::setw(8) << "PID" << std::setw(22) << "NAME"
            << std::setw(14) << "STATE" << "MEMORY\n";
  std::cout << std::string(58, '-') << "\n";

  if (processes.empty()) {
    std::cout << "No processes found.\n\n";
    return;
  }

  for (const ProcessInfo& proc : processes) {
    std::string displayName = proc.name;
    if (displayName.size() > 20) {
      displayName = displayName.substr(0, 17) + "...";
    }

    std::cout << std::left << std::setw(8) << proc.pid << std::setw(22)
              << displayName << std::setw(14)
              << Utils::formatProcessState(proc.state) << Utils::formatMemory(proc.memoryKb)
              << "\n";
  }

  std::cout << "\n";
}

void SystemMonitor::printFooter(const MonitorSnapshot& snapshot) const {
  std::cout << std::fixed << std::setprecision(1);
  std::cout << "Processes: " << snapshot.totalPids
            << " | Scan: " << snapshot.processScanMs << " ms"
            << " | Press 'q' or 'Q' to quit\n";
}

void SystemMonitor::render(const MonitorSnapshot& snapshot) const {
  printHeader(snapshot.uptime);
  printCpuSection(snapshot.cpuPercent);
  printMemorySection(snapshot.memory);
  printProcessSection(snapshot.topProcesses);
  printFooter(snapshot);
}

void SystemMonitor::run() {
  collectorThread_ = std::thread(&SystemMonitor::collectorLoop, this);

  MonitorSnapshot snapshot;
  {
    std::unique_lock<std::mutex> lock(snapshotMutex_);
    snapshotReady_.wait(lock, [this] { return hasSnapshot_ || stop_; });
    snapshot = latestSnapshot_;
  }

  bool running = true;
  while (running) {
    {
      std::lock_guard<std::mutex> lock(snapshotMutex_);
      snapshot = latestSnapshot_;
    }

    Utils::clearScreen();
    render(snapshot);

    if (Utils::kbhit()) {
      const int ch = std::getchar();
      if (ch == 'q' || ch == 'Q') {
        running = false;
      }
    }

    if (running) {
      std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
  }

  stop_ = true;
  snapshotReady_.notify_all();

  Utils::clearScreen();
  std::cout << "Linux System Monitor exited.\n";
}
