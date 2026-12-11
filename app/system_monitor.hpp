#pragma once

// Real system performance sampling.
// Windows: GlobalMemoryStatusEx + GetSystemTimes/GetProcessTimes deltas.
// Other platforms: samples are reported with valid=false (unavailable),
// never fabricated.
struct SystemSample {
    bool valid = false;
    double cpuPercent = 0.0;        // whole-system CPU, 0..100
    double processCpuPercent = 0.0; // this process, 0..100
    double memoryPercent = 0.0;     // physical memory in use, 0..100
    unsigned long long totalMemoryMb = 0;
    unsigned long long usedMemoryMb = 0;
};

class SystemMonitor {
public:
    SystemMonitor() = default;
    // First call establishes CPU baselines (cpu fields may be 0).
    SystemSample sample();

private:
    bool m_hasBaseline = false;
    unsigned long long m_prevIdle = 0;
    unsigned long long m_prevKernel = 0;
    unsigned long long m_prevUser = 0;
    unsigned long long m_prevProcess = 0;
    unsigned long long m_prevWall = 0;
};
