// Build the same private unity source into an isolated Win32 test executable.
// It is deliberately named AC4BFSP.exe, but is not the supported game build.
#include "../AC4Tools.cpp"
#include <limits>
#include <initializer_list>

#define CHECK(condition) do { if (!(condition)) { \
    printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); return false; \
} } while (0)

bool TestBuildGate() {
    CHECK(IsTargetGameProcess());
    InitGameInfo();
    CHECK(!g_supportedBuild);
    CHECK(!g_toggleHoodReady && !g_toggleCrouchReady && !g_freeCamHotkeyReady && !g_lockConsumablesHotkeyReady);
    CHECK(IsSupportedBuild("AC4BFSP.exe", kSupportedGameSha256, 0x400000, kSupportedGameSha256));
    CHECK(!IsSupportedBuild("renamed.exe", kSupportedGameSha256, 0x400000, kSupportedGameSha256));
    CHECK(IsSupportedBuild("AC4BFSP.exe", "unknown", 0x400000, kSupportedGameSha256)); // relaxed gate: hash is diagnostic only
    CHECK(!IsSupportedBuild("AC4BFSP.exe", kSupportedGameSha256, 0x500000, kSupportedGameSha256));
    bool (*installers[])() = {
        InstallPatches, InstallHealthPatch, InstallNoCannonCooldownPatch, InstallStealthModePatch,
        InstallAllyGodmodePatch, InstallTimeIntervalPatch, InstallPlayerHealthPatch,
        InstallInfiniteBreathPatch, InstallNoFallDamagePatch, InstallEagleVisionSprintPatch,
        InstallKillCiviliansNoDesyncPatch, InstallShowCollectiblesPatch, InstallLockConsumablesPatch,
        InstallInventoryPointerPatch, InstallNoclipUpdatePatch, InstallFreeCamPatch,
        InstallGlobalHiddenUnlockPatch, InstallNoReloadPatch, InstallMissionTimerPatch, InstallMissionTimer2Patch,
    };
    for (auto install : installers) CHECK(!install());
    CHECK(!GetPlayerActor() && !GetPlayerEntity() && !GetNoclipComponent());
    CHECK(!ToggleHood() && !ToggleCrouch() && !IsGameNoclipActive());
    CHECK(GetPlayerHoodState() == -1 && GetPlayerCrouchState() == -1);
    g_inventoryBase = 1; g_playerHealthComponent = 1;
    CHECK(!WriteInventoryValueByOffset(0, 100, true));
    CHECK(!AddInventoryValueByOffset(0, 100, "test"));
    DesynchronizeYourself(); UpdateNoclipState(); UpdateFreeCam(); MaintainUnlocks(); ScanAndApplyUnlocks();
    ApplyNoCannonCooldownPatch(); ApplyStealthModePatch(); ApplyEagleVisionSprintPatch(); ApplyKillCiviliansNoDesyncPatch();
    CHECK(g_patches.checkpoint() == 0);
    unsigned char byte = 0x90, patch = 0xCC;
    CHECK(!WriteMemory(&byte, &patch, 1) && byte == 0x90);
    CHECK(!FindMainModulePattern(&byte, 1));
    CHECK(!FindMainModulePatternMasked(&byte, "x", 1));
    g_inventoryBase = 0; g_playerHealthComponent = 0;
    return true;
}

bool TestNumbers() {
    for (const char* text : {"nan", "NaN", "inf", "-inf", "1e999", "1e-999", "", " ", "2oops", "--1"}) {
        CHECK(ParseFiniteFloat(text, 3.0f) == 3.0f);
    }
    CHECK(ParseFiniteFloat(" 2.5 \t", 3.0f) == 2.5f);
    CHECK(SaturatingAdd(INT_MAX - 10, 100) == INT_MAX);
    CHECK(SaturatingAdd(INT_MIN + 10, -100) == INT_MIN);
    CHECK(SaturatingAdd(0, INT_MIN) == INT_MIN);
    CHECK(SaturatingAdd(-1, INT_MAX) == INT_MAX - 1);
    CHECK(SaturatingAdd(40, 100) == 140);
    g_timeScaleEnabled = true;
    for (float number : {std::numeric_limits<float>::quiet_NaN(),
                         std::numeric_limits<float>::infinity(), 0.0f, -1.0f}) {
        g_timeScale = number; UpdateTimeScaleInterval();
        CHECK(g_timeScaleInterval >= 1 && g_timeScaleInterval <= 10000000);
    }
    g_timeScaleEnabled = false; UpdateTimeScaleInterval();
    CHECK(g_timeScaleInterval == 10000);
    return true;
}

bool TestConfigFile() {
    char directory[MAX_PATH]{};
    CHECK(GetModuleFileNameA(nullptr, directory, MAX_PATH));
    char* slash = strrchr(directory, '\\'); CHECK(slash);
    slash[1] = '\0';
    strcat_s(directory, "config-fixture\\");
    CHECK(CreateDirectoryA(directory, nullptr) || GetLastError() == ERROR_ALREADY_EXISTS);
    strcpy_s(g_moduleDir, directory);
    char path[MAX_PATH]{}; ConfigPath(path, sizeof(path));
    CHECK(WritePrivateProfileStringA("UI", "WindowSizeX", "nan", path));
    CHECK(WritePrivateProfileStringA("UI", "WindowPosY", "inf", path));
    CHECK(WritePrivateProfileStringA("Game", "TimeScale", "nan", path));
    CHECK(WritePrivateProfileStringA("Game", "FreeCamSpeed", "1e999", path));
    CHECK(WritePrivateProfileStringA("Noclip", "BoostSpeed", "5junk", path));
    CHECK(WritePrivateProfileStringA("Hotkeys", "HexNoReload", "88", path));
    CHECK(WritePrivateProfileStringA("Hotkeys", "HexNoReloadGamepad", "1", path));
    g_hexTeleportHeight = 200.0f;
    LoadConfig();
    CHECK(!g_actions[kFirstHexAction + kHexNoReload].hotkey);
    CHECK(!g_actions[kFirstHexAction + kHexNoReload].gamepadHotkey);
    CHECK(g_menuSize.x == 680 && g_menuPos.y == 40);
    CHECK(g_timeScale == 0.01f && g_freeCamSpeed == 1 && g_noclipBoostSpeed == 5);
    CHECK(g_hexTeleportHeight == 120.25f);
    g_hexTeleportHeight = 175.625f;
    SaveConfig();
    g_hexTeleportHeight = 0.0f;
    LoadConfig();
    CHECK(g_hexTeleportHeight == 175.625f);
    CHECK(WritePrivateProfileStringA("Hex", "TeleportHeight", "-1", path));
    LoadConfig();
    CHECK(g_hexTeleportHeight == 0.0f);
    CHECK(WritePrivateProfileStringA("Hex", "TeleportHeight", "301", path));
    LoadConfig();
    CHECK(g_hexTeleportHeight == 300.0f);
    CHECK(WritePrivateProfileStringA("Hex", "TeleportHeight", "nan", path));
    LoadConfig();
    CHECK(g_hexTeleportHeight == 120.25f);
    CHECK(DeleteFileA(path));
    CHECK(RemoveDirectoryA(directory));
    g_moduleDir[0] = '\0';
    return true;
}

bool TestPatternScanner() {
    auto* image = static_cast<unsigned char*>(VirtualAlloc(nullptr, 16384, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    CHECK(image);
    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(image);
    dos->e_magic = IMAGE_DOS_SIGNATURE; dos->e_lfanew = 128;
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(image + 128);
    nt->Signature = IMAGE_NT_SIGNATURE; nt->OptionalHeader.SizeOfImage = 16384;
    const unsigned char pattern[] = { 0xAB, 0xBA, 0xDE, 0xCA, 0xFE, 0xED };
    memcpy(image + 4128, pattern, sizeof(pattern));
    CHECK(FindUniqueImagePattern(reinterpret_cast<HMODULE>(image), pattern, nullptr, sizeof(pattern)) == image + 4128);
    memcpy(image + 8224, pattern, sizeof(pattern));
    CHECK(!FindUniqueImagePattern(reinterpret_cast<HMODULE>(image), pattern, nullptr, sizeof(pattern)));
    DWORD old = 0;
    CHECK(VirtualProtect(image + 8192, 4096, PAGE_NOACCESS, &old));
    CHECK(FindUniqueImagePattern(reinterpret_cast<HMODULE>(image), pattern, nullptr, sizeof(pattern)) == image + 4128);
    CHECK(VirtualProtect(image + 4096, 4096, PAGE_READONLY, &old));
    CHECK(!FindUniqueImagePattern(reinterpret_cast<HMODULE>(image), pattern, nullptr, sizeof(pattern)));
    CHECK(VirtualFree(image, 0, MEM_RELEASE));
    CHECK(!FindUniqueImagePattern(reinterpret_cast<HMODULE>(1), pattern, nullptr, sizeof(pattern)));
    return true;
}

DWORD WINAPI TestThread(void*) { return 0; }

bool TestPatchWriter() {
    auto* code = static_cast<unsigned char*>(VirtualAlloc(nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    CHECK(code);
    memset(code, 0x90, 4096);
    unsigned char replacement[5] = {0xE9, 0, 0, 0, 0};
    PatchRegistry registry;
    unsigned char expected[5] = {0x90, 0x90, 0x90, 0x90, 0x90};
    CHECK(registry.Expect(code, expected, sizeof(expected)));
    code[0] = 0xCC; // changed between validation and the actual write
    CHECK(!registry.Write(code, replacement, sizeof(replacement)) && code[0] == 0xCC);
    code[0] = 0x90;
    HANDLE thread = CreateThread(nullptr, 0, TestThread, nullptr, CREATE_SUSPENDED, nullptr);
    CHECK(thread);
    CONTEXT saved{}; saved.ContextFlags = CONTEXT_CONTROL;
    CHECK(GetThreadContext(thread, &saved));
    CONTEXT inside = saved;
    inside.Eip = reinterpret_cast<DWORD>(code + 1);
    CHECK(SetThreadContext(thread, &inside));
    CHECK(!registry.Write(code, replacement, sizeof(replacement))); // in-flight instruction
    CHECK(code[0] == 0x90);
    CHECK(SetThreadContext(thread, &saved));
    CHECK(ResumeThread(thread) != DWORD(-1));
    CHECK(WaitForSingleObject(thread, 5000) == WAIT_OBJECT_0);
    CloseHandle(thread);

    DWORD previous = 0;
    CHECK(VirtualProtect(code, 4096, PAGE_EXECUTE_READ, &previous));
    CHECK(registry.Write(code, replacement, sizeof(replacement)));
    const auto checkpoint = registry.checkpoint();
    CHECK(registry.Write(code + 16, replacement, sizeof(replacement)));
    CHECK(registry.RestoreFrom(checkpoint));
    CHECK(!memcmp(code, replacement, sizeof(replacement)) && code[16] == 0x90);
    MEMORY_BASIC_INFORMATION info{};
    CHECK(VirtualQuery(code, &info, sizeof(info)));
    CHECK(info.Protect == PAGE_EXECUTE_READ);
    CHECK(!registry.Write(code + 1, replacement, sizeof(replacement))); // overlaps
    CHECK(VirtualProtect(code, 4096, PAGE_EXECUTE_READWRITE, &previous));
    code[0] = 0xCC; // simulate another patch owner
    CHECK(!registry.RestoreFrom() && code[0] == 0xCC);
    memcpy(code, replacement, sizeof(replacement));
    CHECK(registry.RestoreFrom());
    for (int i = 0; i < 5; ++i) CHECK(code[i] == 0x90);
    CHECK(!registry.Write(reinterpret_cast<void*>(1), replacement, sizeof(replacement)));
    CHECK(VirtualFree(code, 0, MEM_RELEASE));
    return true;
}

using TestFn = int(WINAPI*)(int);
TestFn g_testOriginal = nullptr;
__declspec(noinline) int WINAPI TestTarget(int value) { return value * 3 + 7; }
int WINAPI TestDetour(int value) { return g_testOriginal(value) + 100; }

bool TestHookLifecycle() {
    CHECK(g_hooks.Initialize() && g_hooks.Initialize());
    CHECK(g_hooks.Create(nullptr, reinterpret_cast<void*>(&TestDetour), reinterpret_cast<void**>(&g_testOriginal)) != MH_OK);
    CHECK(g_hooks.Create(reinterpret_cast<void*>(&TestTarget), reinterpret_cast<void*>(&TestDetour),
                         reinterpret_cast<void**>(&g_testOriginal)) == MH_OK);
    CHECK(g_hooks.Enable(reinterpret_cast<void*>(&TestTarget)) == MH_OK);
    TestFn volatile target = TestTarget;
    CHECK(target(2) == 13); // queued, not yet published
    CHECK(g_hooks.EnableAll());
    CHECK(target(2) == 113);
    CHECK(g_hooks.DisableAll());
    CHECK(target(2) == 13);
    CHECK(g_testOriginal(2) == 13); // in-flight return paths remain valid
    return true;
}

static_assert(HexShiftHour(18.0f, 1) == 19.0f);
static_assert(HexShiftHour(23.5f, 1) == 0.5f);
static_assert(HexShiftHour(0.5f, -1) == 23.5f);
static_assert(HexShiftHour(23.0f, 1) == 0.0f);
static_assert(HexShiftHour(1.5f, -26) == 23.5f);
static_assert(!HexValidAmount(-1) && HexValidAmount(0) && HexValidAmount(100000));
static_assert(!HexValidMarker(0, 0) && HexValidMarker(0, -12));
static_assert(HexShipSalePath(0x1547EB5, 0x1B19D1D, 0x15B7000));
static_assert(!HexShipSalePath(0x1547EB5, 0x1B19D1D, 0x15B7005));
static_assert(!HexShipSalePath(0x1547EB5, 0x1B19DC1, 0x15B7000));
static_assert(HexEnemyShipHealth(400) == 10 && HexEnemyShipHealth(5) == 5);
static_assert(HexEnemyShipHealth(0) == 0 && HexEnemyShipHealth(-50) == -50);

bool TestHexShipVisibility() {
    std::uintptr_t ship[0x550 / 4]{}, model[25]{}, link[33]{}, name[3]{};
    std::uintptr_t player = reinterpret_cast<std::uintptr_t>("Player");
    std::uintptr_t node = reinterpret_cast<std::uintptr_t>(name);
    name[2] = player;
    link[32] = reinterpret_cast<std::uintptr_t>(&node);
    std::uintptr_t parent = reinterpret_cast<std::uintptr_t>(link);
    model[24] = reinterpret_cast<std::uintptr_t>(&parent);
    ship[0xA4 / 4] = reinterpret_cast<std::uintptr_t>(model);
    const auto address = reinterpret_cast<std::uintptr_t>(ship);
    auto& visibility = ship[0x54C / 4];
    for (unsigned initial : {0u, 1u, 3u}) {
        visibility = initial;
        HexHidePlayerShip(address);
        CHECK(visibility == initial);
        HexSetShipInvisibility(true);
        HexHidePlayerShip(address);
        HexHidePlayerShip(address);
        CHECK(visibility == 0);
        HexSetShipInvisibility(false);
        CHECK(visibility == initial);
    }
    HexSetShipInvisibility(true);
    HexHidePlayerShip(address);
    visibility = 2;
    ClearHexToggles();
    CHECK(visibility == 2);
    return true;
}

bool TestHexBerserkTimers() {
    std::uint32_t now[2]{13, 7};
    std::uint32_t targets[][4]{{0, 0, 42, 1}, {0, 0, 75, 9}};
    for (bool active : {true, false}) {
        g_hexToggle[kHexInfBerserkDuration] = active;
        for (auto& target : targets) {
            HexRegs r{};
            r.eax = reinterpret_cast<std::uintptr_t>(now);
            r.esi = reinterpret_cast<std::uintptr_t>(target);
            r.resume = 0x19BD636;
            HexBerserkDuration(&r);
            CHECK(r.resume == (active ? 0x19BD6F6u : 0x19BD636u));
            CHECK(r.ecx == 13 && r.eax == 7);
        }
    }
    CHECK(targets[0][2] == 42 && targets[0][3] == 1);
    CHECK(targets[1][2] == 75 && targets[1][3] == 9);
    return true;
}

bool TestHexItemExclusion() {
    std::uint32_t item[4]{0, 0x0B, 0, 12};
    std::uint32_t stack[6]{};
    HexRegs regs{};
    regs.ecx = reinterpret_cast<std::uintptr_t>(item);
    regs.esp = reinterpret_cast<std::uintptr_t>(stack);
    regs.edx = 3;
    for (bool native : {false, true}) {
        g_lockConsumables = native;
        g_hexToggle[kHexInfBullets] = !native;
        for (bool excluded : {false, true}) {
            stack[5] = excluded ? 0x1B1A23A : 0;
            regs.eax = 12;
            HexItemsSubtract(&regs);
            CHECK(item[3] == (excluded ? 9u : 12u));
        }
    }
    g_lockConsumables = false;
    return true;
}

bool TestHexPriority() {
    HexRegs regs{};
    regs.xmm0[3] = 1.0f;
    for (float height : {0.0f, 120.25f, 300.0f}) {
        HexSetDestination(&regs, 13, -17, height);
        CHECK(regs.xmm0[0] == 13 && regs.xmm0[1] == -17);
        CHECK(regs.xmm0[2] == height && regs.xmm0[3] == 1.0f);
    }
    g_hexNotorietyGroup.installed = true;
    for (int f : {kHexNoNotoriety, kHexMaxNotoriety, kHexNoNotoriety}) {
        g_hexReady[f] = g_hexToggle[f] = true;
        HexAfterToggle(f);
        CHECK(g_hexToggle[kHexNoNotoriety] == (f == kHexNoNotoriety));
        CHECK(g_hexToggle[kHexMaxNotoriety] == (f == kHexMaxNotoriety));
    }
    g_hexNotorietyGroup.installed = false;
    ClearHexToggles();
    HexFailGroup(g_hexNotorietyGroup);
    CHECK(!g_hexReady[kHexNoNotoriety] && !g_hexReady[kHexMaxNotoriety]);
    g_hexNotorietyGroup.failed = false;
    for (int feature : {kHexInvulnerability, kHexInvisibility, kHexInfiniteBreath,
                        kHexNoReload, kHexNoclip, kHexStopCountdown, kHexInfAllies,
                        kHexInfAllyShips, kHexDesync}) {
        CHECK(HexNativeControl(feature));
        CHECK(!g_hexReady[feature]);
    }
    g_hexToggle[kHexInfBullets] = g_hexToggle[kHexInfHarpoons] = true;
    g_hexToggle[kHexInfMoney] = g_hexToggle[kHexInfSwivelAmmo] = true;
    g_lockConsumablesPatchReady = g_lockConsumables = true;
    AfterLockConsumablesToggle();
    CHECK(!g_hexToggle[kHexInfBullets] && !g_hexToggle[kHexInfHarpoons]);
    CHECK(g_hexToggle[kHexInfMoney] && g_hexToggle[kHexInfSwivelAmmo]);
    g_hexReady[kHexInfBullets] = true;
    ToggleActionFromHotkey(kFirstHexAction + kHexInfBullets);
    CHECK(!g_hexToggle[kHexInfBullets]);
    TriggerActionFromGamepadHotkey(kFirstHexAction + kHexInfBullets);
    CHECK(!g_hexToggle[kHexInfBullets]);
    g_lockConsumablesPatchReady = g_lockConsumables = false;
    AfterLockConsumablesToggle();
    CHECK(!g_hexToggle[kHexInfBullets] && !HexBlockedBy(kHexInfBullets));
    g_hexReady[kHexInfBullets] = false;
    g_hexToggle[kHexFastShipGuns] = true;
    g_noCannonCooldown = true;
    AfterNoCannonCooldownToggle();
    CHECK(!g_hexToggle[kHexFastShipGuns] && HexBlockedBy(kHexFastShipGuns));
    g_noCannonCooldown = false;
    ClearHexToggles();
    return true;
}

bool TestPresentSlots() {
    PresentSlots slots;
    void* original = reinterpret_cast<void*>(&TestTarget);
    void* detour = reinterpret_cast<void*>(&TestDetour);
    void* other = reinterpret_cast<void*>(&TestPresentSlots);
    void* bootstrap = original;
    void* game = original;
    CHECK(slots.Install(&bootstrap, original, detour));
    CHECK(slots.Install(&bootstrap, original, detour));
    CHECK(slots.Install(&game, original, detour));
    CHECK(bootstrap == detour && game == detour);
    game = other; // A later overlay took ownership.
    CHECK(!slots.Install(&game, original, detour));
    CHECK(slots.Restore(detour));
    CHECK(bootstrap == original && game == other);
    CHECK(slots.Restore(detour));
    return true;
}

bool TestCaveStateAndShutdown() {
    g_enabled = true; g_freeCamX = 1.25f; PublishCaveState();
    CHECK(g_enabledCell.load() == 1 && g_freeCamXCell.load() == 1.25f);
    void* unused = g_caves.Allocate(64);
    void* published = g_caves.Allocate(64);
    CHECK(unused && published);
    g_caves.Publish(published);
    CHECK(ShutdownRuntime());
    CHECK(g_stopping.load() && g_stopped.load() && !g_enabledCell.load());
    MEMORY_BASIC_INFORMATION info{};
    CHECK(VirtualQuery(unused, &info, sizeof(info)) && info.State == MEM_FREE);
    CHECK(VirtualQuery(published, &info, sizeof(info)) && info.State == MEM_COMMIT);
    CHECK(ShutdownRuntime()); // idempotent
    // This synthetic cave has never actually executed and can be freed in the test.
    CHECK(VirtualFree(published, 0, MEM_RELEASE));
    return true;
}

int main() {
    if (!TestBuildGate() || !TestNumbers() || !TestConfigFile() || !TestPatternScanner() || !TestPatchWriter() ||
        !TestHookLifecycle() || !TestHexShipVisibility() || !TestHexBerserkTimers() ||
        !TestHexItemExclusion() || !TestHexPriority() ||
        !TestPresentSlots() || !TestCaveStateAndShutdown()) return 1;
    puts("PASS: unsupported-build gates, numeric parsing, patch ownership/quiescence, hooks, shutdown.");
    return 0;
}
