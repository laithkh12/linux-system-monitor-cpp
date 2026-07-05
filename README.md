# Linux System Monitor (C++)

A terminal-based Linux system monitoring tool written in C++17. It reads real system metrics from the Linux `/proc` filesystem and displays them in a clean, refreshing CLI dashboard — similar to a lightweight version of `top`.

> **Platform requirement:** This project **must be built and run on Linux or WSL2**. It depends on the Linux `/proc` filesystem and will not work on native Windows or macOS.

## Features

- **CPU usage** — percentage calculated from consecutive `/proc/stat` samples
- **Memory usage** — total, used, and free memory from `/proc/meminfo`
- **System uptime** — from `/proc/uptime`
- **Process list** — top processes by memory usage with PID, name, state, and RSS
- **Live refresh** — dashboard updates every 1 second
- **Multi-threaded architecture** — background collector thread reads `/proc`; main thread renders
- **Process scan caching** — per-PID name cache avoids re-reading `/proc/PID/comm` on every refresh
- **Built-in benchmark** — measure process-scan time vs PID count with `--benchmark`
- **Clean exit** — press `q` or `Q` to quit; terminal settings are restored
- **Graceful error handling** — missing or unreadable `/proc` files show `N/A` instead of crashing

## Technologies Used

- C++17
- CMake
- Linux `/proc` filesystem
- Standard library only (no ncurses or third-party libraries)

## Installation (Linux / WSL2)

Install the required build tools:

```bash
sudo apt update
sudo apt install build-essential cmake git
```

## Build Instructions

```bash
git clone https://github.com/YOUR_USERNAME/linux-system-monitor-cpp.git
cd linux-system-monitor-cpp
mkdir build
cd build
cmake ..
make
```

The executable is created as `./linux-system-monitor`.

## Run Instructions

From the `build` directory:

```bash
./linux-system-monitor
```

Press `q` or `Q` to quit.

### Benchmark mode

Measure process-scan performance (cold vs warm cache):

```bash
./linux-system-monitor --benchmark
./linux-system-monitor --benchmark 20
```

Example output:

```text
Process scan benchmark (10 iterations)
----------------------------------------------------
Cold cache (1 scan):  45.23 ms | PIDs: 248
Warm cache (10 scans): min=12.10 ms, avg=13.05 ms, max=14.88 ms | PIDs: 248
----------------------------------------------------
Per-PID scan cost (avg): 0.05 ms
```

## Example Output

```
============================================================
              Linux System Monitor (C++17)
============================================================
Uptime: 2h 14m 32s

--- CPU ---
Usage: 12.4%

--- Memory ---
Total: 15.6 GB
Used:  6.2 GB
Free:  8.9 GB

--- Top Processes (by memory) ---
PID     NAME                  STATE         MEMORY
----------------------------------------------------------
1234    firefox               Sleeping      842.3 MB
5678    code                  Running       612.1 MB
9012    systemd-journal       Sleeping      128.4 MB
...

Press 'q' or 'Q' to quit | Refreshing every 1 second
```

The live dashboard also shows process count and scan time:

```text
Processes: 248 | Scan: 13.2 ms | Press 'q' or 'Q' to quit
```

## Project Structure

```text
linux-system-monitor-cpp/
├── CMakeLists.txt
├── README.md
├── .gitignore
├── include/
│   ├── SystemMonitor.h
│   ├── CpuMonitor.h
│   ├── MemoryMonitor.h
│   ├── ProcessMonitor.h
│   ├── MonitorSnapshot.h
│   └── Utils.h
├── src/
│   ├── main.cpp
│   ├── SystemMonitor.cpp
│   ├── CpuMonitor.cpp
│   ├── MemoryMonitor.cpp
│   ├── ProcessMonitor.cpp
│   └── Utils.cpp
└── docs/
    └── screenshots.md
```

## What I Learned

- Parsing the Linux `/proc` filesystem to collect CPU, memory, uptime, and process data
- Computing CPU usage from jiffies deltas between consecutive `/proc/stat` reads
- Building a modular C++ architecture with separate monitor classes
- Managing terminal I/O with `termios`, ANSI escape codes, and non-blocking input via `select()`
- Writing portable CMake builds with C++17 and defensive error handling for live system data
- Separating data collection and rendering across threads with mutex-protected snapshots
- Optimizing `/proc` traversal with per-PID caching and scan-time benchmarking

## Design Notes

### Threading model

The monitor uses a **producer-consumer** pattern:

- **Collector thread** — reads `/proc/stat`, `/proc/meminfo`, `/proc/uptime`, and scans `/proc` for processes every second
- **Main thread** — renders the latest `MonitorSnapshot` and handles keyboard input

A `std::mutex` and `MonitorSnapshot` struct decouple I/O from rendering so the UI stays responsive even when process scans take longer on busy systems.

### CPU measurement

CPU usage is computed from **jiffies deltas** between consecutive reads of the aggregate `cpu` line in `/proc/stat`. The first sample establishes a baseline; each subsequent `update()` call reads once and compares against the previous sample.

### Process scan optimization

Process enumeration is the most expensive operation. Optimizations include:

- **Per-PID name cache** — `/proc/PID/comm` is read once per process lifetime; only `stat` and `status` are re-read each cycle for state and memory
- **Stale entry eviction** — PIDs that disappear between scans are removed from the cache
- **Scan timing** — each refresh records elapsed milliseconds, displayed in the dashboard footer

### Benchmarking

`--benchmark` runs a cold-cache scan followed by repeated warm-cache scans. This demonstrates how caching reduces per-refresh overhead as PID count grows — useful when evaluating monitoring cost on production-scale systems.

### Error handling

All `/proc` reads use defensive I/O. Missing files (e.g., a process exiting mid-scan) are skipped. Terminal raw-mode setup failure is non-fatal; the monitor continues with a warning.

## Future Improvements

- Per-core CPU usage from `/proc/stat` cpu0, cpu1, ...
- Sortable process columns (CPU, PID, name)
- Disk and network statistics from `/proc/diskstats` and `/proc/net/dev`
- Configurable refresh interval
- Optional color-coded output for thresholds
- Incremental `/proc` scanning using `inotify` or directory diffing

## License

MIT License — feel free to use this project for learning and portfolio purposes.
