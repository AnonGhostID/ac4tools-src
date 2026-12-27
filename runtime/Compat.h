#pragma once
#include <windows.h>
#include <cstdint>
#include <cstring>
// MinGW GCC has no MSVC SEH. Map __try/__except to C++ exceptions so the
// source builds; access violations are NOT caught by catch(...), so new
// code must guard game pointers with the VirtualQuery helpers below.
#ifndef _MSC_VER
#define __try try
#define __except(x) catch (...)
#endif
inline bool SafeMemoryRange(const void* address, std::size_t size, bool write) {
    if (!address || !size) return false;
    const auto start = reinterpret_cast<std::uintptr_t>(address);
    if (start + size < start) return false;
    std::uintptr_t cursor = start;
    while (cursor < start + size) {
        MEMORY_BASIC_INFORMATION info{};
        if (!VirtualQuery(reinterpret_cast<void*>(cursor), &info, sizeof(info))) return false;
        if (info.State != MEM_COMMIT || (info.Protect & PAGE_GUARD)) return false;
        const DWORD protect = info.Protect & 0xFF;
        const bool readable = protect == PAGE_READONLY || protect == PAGE_READWRITE ||
            protect == PAGE_WRITECOPY || protect == PAGE_EXECUTE_READ ||
            protect == PAGE_EXECUTE_READWRITE || protect == PAGE_EXECUTE_WRITECOPY;
        const bool writable = protect == PAGE_READWRITE || protect == PAGE_WRITECOPY ||
            protect == PAGE_EXECUTE_READWRITE || protect == PAGE_EXECUTE_WRITECOPY;
        if (!readable || (write && !writable)) return false;
        const auto regionEnd = reinterpret_cast<std::uintptr_t>(info.BaseAddress) + info.RegionSize;
        if (regionEnd <= cursor) return false;
        cursor = regionEnd;
    }
    return true;
}
template <typename T> inline bool SafeReadValue(std::uintptr_t address, T& out) {
    if (!SafeMemoryRange(reinterpret_cast<void*>(address), sizeof(T), false)) return false;
    memcpy(&out, reinterpret_cast<void*>(address), sizeof(T));
    return true;
}
template <typename T> inline bool SafeWriteValue(std::uintptr_t address, const T& value) {
    if (!SafeMemoryRange(reinterpret_cast<void*>(address), sizeof(T), true)) return false;
    memcpy(reinterpret_cast<void*>(address), &value, sizeof(T));
    return true;
}
inline std::uintptr_t SafeReadPtr(std::uintptr_t address) {
    std::uintptr_t value = 0;
    return SafeReadValue(address, value) ? value : 0;
}
