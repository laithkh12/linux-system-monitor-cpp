#include "ProcessMonitor.h"
#include "SystemMonitor.h"

#include <iomanip>
#include <iostream>
#include <string>

#ifndef __linux__
int main() {
  std::cerr << "Error: linux-system-monitor requires Linux or WSL2.\n"
            << "This program reads metrics from the Linux /proc filesystem.\n";
  return 1;
}
#else
namespace {

void runBenchmark(int iterations) {
  ProcessMonitor monitor;

  std::cout << "Process scan benchmark (" << iterations << " iterations)\n";
  std::cout << std::string(52, '-') << "\n";

  const ProcessBenchmarkResult cold = [&monitor, iterations]() {
    monitor.clearCache();
    return monitor.runBenchmark(1);
  }();

  std::cout << std::fixed << std::setprecision(2);
  std::cout << "Cold cache (1 scan):  " << cold.avgMs << " ms | PIDs: " << cold.pidCount
            << "\n";

  const ProcessBenchmarkResult warm = monitor.runBenchmark(iterations);

  std::cout << "Warm cache (" << warm.iterations
            << " scans): min=" << warm.minMs << " ms, avg=" << warm.avgMs
            << " ms, max=" << warm.maxMs << " ms | PIDs: " << warm.pidCount << "\n";
  std::cout << std::string(52, '-') << "\n";
  std::cout << "Per-PID scan cost (avg): "
            << (warm.pidCount > 0 ? warm.avgMs / static_cast<double>(warm.pidCount) : 0.0)
            << " ms\n";
}

void printUsage(const char* programName) {
  std::cout << "Usage:\n"
            << "  " << programName << "              Run interactive monitor\n"
            << "  " << programName << " --benchmark  Run process scan benchmark\n"
            << "  " << programName << " --benchmark N  Run benchmark for N iterations\n";
}

}  // namespace

int main(int argc, char* argv[]) {
  if (argc > 1) {
    const std::string arg = argv[1];
    if (arg == "--help" || arg == "-h") {
      printUsage(argv[0]);
      return 0;
    }

    if (arg == "--benchmark") {
      int iterations = 10;
      if (argc > 2) {
        iterations = std::stoi(argv[2]);
      }
      runBenchmark(iterations);
      return 0;
    }

    std::cerr << "Unknown option: " << arg << "\n";
    printUsage(argv[0]);
    return 1;
  }

  SystemMonitor monitor;
  monitor.run();
  return 0;
}
#endif
