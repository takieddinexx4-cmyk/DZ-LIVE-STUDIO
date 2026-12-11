#include "system_monitor.hpp"

#include <algorithm>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace {
unsigned long long fileTimeToU64(const FILETIME& ft) {
    return (static_cast<unsigned long long>(ft.dwHighDateTime) << 32) | ft.dwLowDateTime;
}
} // namespace
#endif

SystemSample SystemMonitor::sample() {
    SystemSample out;
#ifdef _WIN32
    MEMORYSTATUSEX mem{};
    mem.dwLength = sizeof(mem);
    if (GlobalMemoryStatusEx(&mem) == FALSE)
        return out;
    out.valid = true;
    out.memoryPercent = static_cast<double>(mem.dwMemoryLoad);
    out.totalMemoryMb = mem.ullTotalPhys / (1024ULL * 1024ULL);
    out.usedMemoryMb = (mem.ullTotalPhys - mem.ullAvailPhys) / (1024ULL * 1024ULL);

    FILETIME idle{}, kernel{}, user{};
    FILETIME procCreate{}, procExit{}, procKernel{}, procUser{};
    const bool haveSystem = GetSystemTimes(&idle, &kernel, &user) != FALSE;
    const bool haveProcess =
        GetProcessTimes(GetCurrentProcess(), &procCreate, &procExit, &procKernel, &procUser) != FALSE;
    if (haveSystem) {
        const unsigned long long idleNow = fileTimeToU64(idle);
        const unsigned long long kernelNow = fileTimeToU64(kernel);
        const unsigned long long userNow = fileTimeToU64(user);
        const unsigned long long processNow =
            haveProcess ? fileTimeToU64(procKernel) + fileTimeToU64(procUser) : 0ULL;
        const unsigned long long wallNow = kernelNow + userNow; // total CPU time across cores
        if (m_hasBaseline && wallNow > m_prevWall) {
            const double totalDelta = static_cast<double>(wallNow - m_prevWall);
            const double idleDelta = static_cast<double>(idleNow - m_prevIdle);
            out.cpuPercent = std::clamp(100.0 * (1.0 - idleDelta / totalDelta), 0.0, 100.0);
            if (haveProcess && processNow >= m_prevProcess)
                out.processCpuPercent =
                    std::clamp(100.0 * static_cast<double>(processNow - m_prevProcess) / totalDelta,
                               0.0, 100.0);
        }
        m_prevIdle = idleNow;
        m_prevKernel = kernelNow;
        m_prevUser = userNow;
        m_prevProcess = processNow;
        m_prevWall = wallNow;
        m_hasBaseline = true;
    }
    return out;
#else
    return out; // valid=false: unavailable on this platform, not fabricated.
#endif
}
