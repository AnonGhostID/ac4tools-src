#pragma once
#include <cstdint>
#include <cstring>

// Relaxed gate (hex-features fork): name + image base only. The SHA256 is
// computed and logged as a diagnostic; safety comes from every feature
// byte-checking its own patch site and refusing individually on mismatch
// (v1.07 behaviour). sha256/expectedSha256 kept for call-site compatibility.
inline bool IsSupportedBuild(const char* exe, const char* sha256, std::uintptr_t imageBase,
                             const char* expectedSha256) {
    (void)sha256; (void)expectedSha256;
    return exe && _stricmp(exe, "AC4BFSP.exe") == 0 && imageBase == 0x00400000;
}
