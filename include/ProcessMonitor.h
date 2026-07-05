#pragma once

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

struct ProcessInfo {
  int pid = 0;
  std::string name;
  char state = '?';
  unsigned long memoryKb = 0;
};

struct ProcessBenchmarkResult {
  std::size_t pidCount = 0;
  double minMs = 0.0;
  double avgMs = 0.0;
  double maxMs = 0.0;
  int iterations = 0;
};

class ProcessMonitor {
public:
  // Scan /proc with per-PID caching and update the internal process list.
  bool refresh();

  // Return top N processes from the last refresh, sorted by memory (descending).
  std::vector<ProcessInfo> getTopProcesses(std::size_t count) const;

  std::size_t getPidCount() const;
  double getLastScanMs() const;

  // Run repeated scans and report timing statistics.
  ProcessBenchmarkResult runBenchmark(int iterations = 10);

  void clearCache();

private:
  struct CachedProcess {
    std::string name;
    bool nameCached = false;
  };

  bool readProcessInfo(int pid, ProcessInfo& info);

  std::vector<ProcessInfo> processes_;
  std::unordered_map<int, CachedProcess> cache_;
  std::size_t pidCount_ = 0;
  double lastScanMs_ = 0.0;
};
