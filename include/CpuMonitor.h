#pragma once

class CpuMonitor {
public:
  // Read /proc/stat once and compute usage from the previous sample.
  // Returns true on success.
  bool update();

  // CPU usage percentage (0-100). Returns -1.0 if no prior sample yet.
  double getUsagePercent() const;

private:
  unsigned long long prevIdle_ = 0;
  unsigned long long prevTotal_ = 0;
  double usagePercent_ = -1.0;
  bool hasPreviousSample_ = false;
};
