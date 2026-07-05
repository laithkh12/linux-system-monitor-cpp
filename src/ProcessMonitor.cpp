#include "ProcessMonitor.h"

#include "Utils.h"

#include <algorithm>
#include <chrono>
#include <cctype>
#include <dirent.h>
#include <numeric>
#include <string>
#include <unordered_set>

namespace {

bool isNumericPid(const std::string& name) {
  if (name.empty()) {
    return false;
  }

  for (char ch : name) {
    if (!std::isdigit(static_cast<unsigned char>(ch))) {
      return false;
    }
  }

  return true;
}

std::string trimNewline(std::string value) {
  while (!value.empty() && (value.back() == '\n' || value.back() == '\r')) {
    value.pop_back();
  }
  return value;
}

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

bool parseProcessStat(const std::string& statContent, char& state) {
  const auto openParen = statContent.find('(');
  const auto closeParen = statContent.rfind(')');
  if (openParen == std::string::npos || closeParen == std::string::npos ||
      closeParen <= openParen) {
    return false;
  }

  const std::string afterName = statContent.substr(closeParen + 2);
  if (afterName.empty()) {
    return false;
  }

  state = afterName[0];
  return true;
}

unsigned long parseVmRss(const std::string& statusContent) {
  const auto pos = statusContent.find("VmRSS:");
  if (pos == std::string::npos) {
    return 0;
  }

  std::string line = statusContent.substr(pos);
  const auto newline = line.find('\n');
  if (newline != std::string::npos) {
    line = line.substr(0, newline);
  }

  return parseMeminfoValue(line);
}

}  // namespace

void ProcessMonitor::clearCache() {
  cache_.clear();
  processes_.clear();
  pidCount_ = 0;
  lastScanMs_ = 0.0;
}

bool ProcessMonitor::readProcessInfo(int pid, ProcessInfo& info) {
  const std::string pidStr = std::to_string(pid);
  const std::string procPath = "/proc/" + pidStr;

  info.pid = pid;
  CachedProcess& cached = cache_[pid];

  if (cached.nameCached) {
    info.name = cached.name;
  } else {
    const auto comm = Utils::readFile(procPath + "/comm");
    if (comm) {
      info.name = trimNewline(*comm);
      cached.name = info.name;
      cached.nameCached = true;
    }
  }

  const auto stat = Utils::readFile(procPath + "/stat");
  if (stat) {
    char state = '?';
    if (parseProcessStat(*stat, state)) {
      info.state = state;
    }

    if (info.name.empty()) {
      const auto openParen = stat->find('(');
      const auto closeParen = stat->rfind(')');
      if (openParen != std::string::npos && closeParen != std::string::npos &&
          closeParen > openParen) {
        info.name = stat->substr(openParen + 1, closeParen - openParen - 1);
        cached.name = info.name;
        cached.nameCached = true;
      }
    }
  }

  const auto status = Utils::readFile(procPath + "/status");
  if (status) {
    info.memoryKb = parseVmRss(*status);
  }

  if (info.name.empty()) {
    info.name = "[unknown]";
  }

  return !info.name.empty();
}

bool ProcessMonitor::refresh() {
  const auto start = std::chrono::steady_clock::now();

  DIR* procDir = opendir("/proc");
  if (!procDir) {
    return false;
  }

  std::unordered_set<int> activePids;
  std::vector<ProcessInfo> refreshedProcesses;

  dirent* entry = nullptr;
  while ((entry = readdir(procDir)) != nullptr) {
    const std::string pidStr(entry->d_name);
    if (!isNumericPid(pidStr)) {
      continue;
    }

    const int pid = std::stoi(pidStr);
    activePids.insert(pid);

    ProcessInfo info;
    if (readProcessInfo(pid, info)) {
      refreshedProcesses.push_back(info);
    }
  }

  closedir(procDir);

  for (auto it = cache_.begin(); it != cache_.end();) {
    if (activePids.count(it->first) == 0) {
      it = cache_.erase(it);
    } else {
      ++it;
    }
  }

  processes_ = std::move(refreshedProcesses);
  pidCount_ = activePids.size();

  const auto end = std::chrono::steady_clock::now();
  lastScanMs_ = std::chrono::duration<double, std::milli>(end - start).count();
  return true;
}

std::vector<ProcessInfo> ProcessMonitor::getTopProcesses(std::size_t count) const {
  std::vector<ProcessInfo> top = processes_;

  std::sort(top.begin(), top.end(), [](const ProcessInfo& a, const ProcessInfo& b) {
    return a.memoryKb > b.memoryKb;
  });

  if (top.size() > count) {
    top.resize(count);
  }

  return top;
}

std::size_t ProcessMonitor::getPidCount() const {
  return pidCount_;
}

double ProcessMonitor::getLastScanMs() const {
  return lastScanMs_;
}

ProcessBenchmarkResult ProcessMonitor::runBenchmark(int iterations) {
  ProcessBenchmarkResult result;
  result.iterations = iterations;

  if (iterations <= 0) {
    return result;
  }

  std::vector<double> timings;
  timings.reserve(static_cast<std::size_t>(iterations));

  clearCache();
  refresh();

  for (int i = 0; i < iterations; ++i) {
    refresh();
    timings.push_back(lastScanMs_);
    result.pidCount = pidCount_;
  }

  result.minMs = *std::min_element(timings.begin(), timings.end());
  result.maxMs = *std::max_element(timings.begin(), timings.end());
  result.avgMs =
      std::accumulate(timings.begin(), timings.end(), 0.0) /
      static_cast<double>(timings.size());

  return result;
}
