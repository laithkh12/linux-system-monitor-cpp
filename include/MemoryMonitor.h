#pragma once

struct MemoryInfo {
  unsigned long totalKb = 0;
  unsigned long usedKb = 0;
  unsigned long freeKb = 0;
  bool valid = false;
};

class MemoryMonitor {
public:
  // Read memory stats from /proc/meminfo.
  bool update();

  const MemoryInfo& getInfo() const;

private:
  MemoryInfo info_;
};
