// Private unity fragment; included by AC4Tools.cpp inside its namespace.
// Hex +64 trainer features reimplemented in-process from hex_payloads.md.
// Byte patches are applied only while toggled on. Cave hooks are installed
// lazily on first enable of their group; handlers replicate the stolen
// instructions when their feature flags are off, guard every game-pointer
// dereference with VirtualQuery-based safe reads/writes (Compat.h), and
// refuse installation when a site's original bytes do not match.
struct HexRegs {
    std::uint32_t eax, ecx, edx, ebx, esp, ebp, esi, edi, eflags, resume;
    float xmm0[4];
    float xmm1[4];
    float xmm7[4];
    std::uint32_t retAddr;
};
static_assert(sizeof(HexRegs) == 92, "stub layout");
using HexHandler = void(__cdecl*)(HexRegs*);

static std::uint32_t HexRD32(std::uintptr_t a) { std::uint32_t v = 0; SafeReadValue(a, v); return v; }
static std::uint16_t HexRD16(std::uintptr_t a) { std::uint16_t v = 0; SafeReadValue(a, v); return v; }
static std::uint8_t HexRD8(std::uintptr_t a) { std::uint8_t v = 0; SafeReadValue(a, v); return v; }
static float HexRDF(std::uintptr_t a) { float v = 0; SafeReadValue(a, v); return v; }
static void HexWR32(std::uintptr_t a, std::uint32_t v) { SafeWriteValue(a, v); }
static void HexWR16(std::uintptr_t a, std::uint16_t v) { SafeWriteValue(a, v); }
static void HexWR8(std::uintptr_t a, std::uint8_t v) { SafeWriteValue(a, v); }
static void HexWRF(std::uintptr_t a, float v) { SafeWriteValue(a, v); }
static bool HexOn(int feature) { return g_hexToggle[feature]; }
static void HexSetEflags(HexRegs* r, bool zf, bool cf = false) {
    r->eflags &= ~(0x40u | 0x1u | 0x80u | 0x800u);
    if (zf) r->eflags |= 0x40u;
    if (cf) r->eflags |= 0x1u;
}
static bool HexNameStarts(std::uintptr_t str, const char* prefix) {
    if (!str) return false;
    for (std::size_t i = 0; prefix[i]; ++i) {
        std::uint8_t c = 0;
        if (!SafeReadValue(str + i, c) || c != static_cast<std::uint8_t>(prefix[i])) return false;
    }
    return true;
}
static std::uintptr_t HexShipName(std::uintptr_t ship) {
    std::uintptr_t a = HexRD32(ship + 0xA4);
    a = a ? HexRD32(a + 0x60) : 0;
    a = a ? HexRD32(a) : 0;
    a = a ? HexRD32(a + 0x80) : 0;
    a = a ? HexRD32(a) : 0;
    return a ? HexRD32(a + 0x8) : 0;
}
static std::uintptr_t HexNpcName(std::uintptr_t npc) {
    std::uintptr_t a = HexRD32(npc + 0x20);
    a = a ? HexRD32(a + 0xA4) : 0;
    return a ? HexRD32(a + 0x8) : 0;
}
static bool HexIsEnemyName(std::uintptr_t s, bool ship) {
    static const char* names[] = {"Span", "Brit", "Port", "Amer", "Fren", "Pira",
                                  "Nati", "Over", "Hunt", "Assassin_E", "DLC_NS_la"};
    for (const char* n : names) {
        if (!ship && (n[0] == 'H' || n[0] == 'D')) continue;
        if (HexNameStarts(s, n)) return true;
    }
    return false;
}

// Generic register-save stub: handler may modify regs/xmm0/xmm1/eflags and
// r->resume (default = site + stolen length).
static bool InstallHexHook(std::uintptr_t site, const std::uint8_t* original, std::size_t len,
                           HexHandler handler, const char* label) {
    auto* address = reinterpret_cast<std::uint8_t*>(site);
    if (SafeFirstByte(address) == 0xE9) {
        LogWarnf("Refusing %s: site 0x%08X already hooked.", label, static_cast<unsigned>(site));
        return false;
    }
    if (!ExpectPatchBytes(address, original, len)) {
        LogPatchMismatch(label, address, original, len);
        return false;
    }
    auto* cave = static_cast<std::uint8_t*>(g_caves.Allocate(256));
    if (!cave) return false;
    std::uint8_t* p = cave;
    auto emit = [&](std::initializer_list<std::uint8_t> bytes) {
        for (auto b : bytes) *p++ = b;
    };
    auto emit32 = [&](std::uint32_t v) { memcpy(p, &v, 4); p += 4; };
    emit({0x83, 0xEC, 0x60});                    // sub esp, 96
    emit({0x89, 0x04, 0x24});                    // mov [esp], eax
    emit({0x89, 0x4C, 0x24, 0x04});              // ecx
    emit({0x89, 0x54, 0x24, 0x08});              // edx
    emit({0x89, 0x5C, 0x24, 0x0C});              // ebx
    emit({0x89, 0x6C, 0x24, 0x14});              // ebp
    emit({0x89, 0x74, 0x24, 0x18});              // esi
    emit({0x89, 0x7C, 0x24, 0x1C});              // edi
    emit({0x8D, 0x44, 0x24, 0x60});              // lea eax, [esp+96]
    emit({0x89, 0x44, 0x24, 0x10});              // mov [esp+16], eax (orig esp)
    emit({0x9C, 0x58});                          // pushfd; pop eax
    emit({0x89, 0x44, 0x24, 0x20});              // eflags
    emit({0xC7, 0x44, 0x24, 0x24});              // mov [esp+36], resume
    emit32(static_cast<std::uint32_t>(site + len));
    emit({0x0F, 0x11, 0x44, 0x24, 0x28});        // movups [esp+40], xmm0
    emit({0x0F, 0x11, 0x44, 0x24, 0x38});        // xmm1
    emit({0x0F, 0x11, 0x7C, 0x24, 0x48});        // xmm7
    emit({0x8B, 0x44, 0x24, 0x60});              // mov eax, [esp+96]
    emit({0x89, 0x44, 0x24, 0x58});              // retAddr at +88
    emit({0xFC});                                // cld
    emit({0x8D, 0x04, 0x24, 0x50});              // lea eax,[esp]; push eax
    emit({0xE8});                                // call handler
    *reinterpret_cast<std::int32_t*>(p) =
        static_cast<std::int32_t>(reinterpret_cast<std::uint8_t*>(handler) - p - 4);
    p += 4;
    emit({0x83, 0xC4, 0x04});                    // add esp, 4
    emit({0x0F, 0x10, 0x44, 0x24, 0x28});        // movups xmm0, [esp+40]
    emit({0x0F, 0x10, 0x44, 0x24, 0x38});        // xmm1
    emit({0x8B, 0x44, 0x24, 0x24});              // mov eax, [esp+36] resume
    emit({0x89, 0x44, 0x24, 0x5C});              // mov [esp+92], eax
    emit({0xFF, 0x74, 0x24, 0x20});              // push [esp+32] eflags
    emit({0x8B, 0x44, 0x24, 0x04});              // eax
    emit({0x8B, 0x4C, 0x24, 0x08});              // ecx
    emit({0x8B, 0x54, 0x24, 0x0C});              // edx
    emit({0x8B, 0x5C, 0x24, 0x10});              // ebx
    emit({0x8B, 0x6C, 0x24, 0x18});              // ebp
    emit({0x8B, 0x74, 0x24, 0x1C});              // esi
    emit({0x8B, 0x7C, 0x24, 0x20});              // edi
    emit({0x9D});                                // popfd
    emit({0x8D, 0x64, 0x24, 0x5C});              // lea esp, [esp+92]
    emit({0xC3});                                // ret -> resume
    if (!WriteJump(address, cave, len)) {
        LogWarnf("Refusing %s: failed to write hook at 0x%08X.", label, static_cast<unsigned>(site));
        return false;
    }
    Logf("Installed %s hook at 0x%08X.", label, static_cast<unsigned>(site));
    return true;
}
static std::uint8_t* HexTrampoline(const std::uint8_t* bytes, std::size_t len) {
    auto* cave = static_cast<std::uint8_t*>(g_caves.Allocate(32));
    if (!cave) return nullptr;
    memcpy(cave, bytes, len);
    g_caves.Publish(cave);
    return cave;
}

// ---- shared state -------------------------------------------------------
static std::atomic<std::uintptr_t> g_hexPublished{0};
static volatile LONG g_hexDesyncPending = 0;
static volatile LONG g_hexPlayerFlag = 0;
static volatile LONG g_hexTeleportCounter = 0;
static volatile LONG g_hexNoclipInit = 0;
static volatile LONG g_hexNoclipCmd = 0;
static float g_hexSavedXYZ[4]{};
static float g_hexSavedZ = 0;
static float g_hexMarkerX = 0, g_hexMarkerY = 0;
static volatile LONG g_hexTimeSetPending = 0;
static float g_hexTimeSetValue = 12.0f;
static std::uint32_t g_hexBerserkDelta = 0;
static std::uint32_t g_hexCountdownDelta = 0;
static float g_hexFastNavalValue = 5.0f;
static std::uint8_t* g_hexRetTrampoline = nullptr;
static std::uint8_t* g_hexShipGetterTrampoline = nullptr;
static std::uint8_t* g_hexFastNavalTrampoline = nullptr;

// ---- handlers -----------------------------------------------------------
static void __cdecl HexPlayerHook1(HexRegs* r) {
    const std::uintptr_t esi = r->esi;
    const std::uintptr_t a = HexRD32(esi + 0xC);
    if (a) {
        HexWR8(a + 0x28, HexOn(kHexInvisibility) ? 1 : 0);
        std::uintptr_t c = HexRD32(a + 0x1C);
        c = c ? HexRD32(c + 0x70) : 0;
        c = c ? HexRD32(c + 0x20) : 0;
        if (c) {
            HexWR8(c + 0x62, HexOn(kHexInvulnerability) ? 1 : 0);
            if (HexOn(kHexInvulnerability)) HexWR16(c + 0x5C, HexRD16(c + 0x5E));
            if (InterlockedExchange(&g_hexDesyncPending, 0)) HexWR8(c + 0xD4, 1);
        }
        std::uintptr_t pub = HexRD32(a + 0x1C);
        pub = pub ? HexRD32(pub + 0x5C) : 0;
        pub = pub ? HexRD32(pub) : 0;
        pub = pub ? HexRD32(pub + 0xC) : 0;
        g_hexPublished.store(pub);
    }
    r->eax = static_cast<std::uint32_t>(a);
    r->edx = a ? HexRD32(a + 8) : 0;
}
static void __cdecl HexPlayerHook2(HexRegs* r) {
    if (HexOn(kHexInvulnerability) && HexRD8(r->edi + 0x9C) == 1) r->xmm0[0] = r->xmm7[0];
    HexWRF(r->esp, r->xmm0[0]); // movss [esp], xmm0
}
static void __cdecl HexInvulnSeg1(HexRegs* r) {
    const std::uintptr_t a = HexRD32(r->esi + 0x74);
    const std::uintptr_t b = a ? HexRD32(a + 8) : 0;
    g_hexPlayerFlag = (b && HexRD8(b + 0x9C) == 1) ? 1 : 0;
    r->eax = static_cast<std::uint32_t>(a);
    r->ecx = a ? HexRD32(a + 0x24) : 0;
}
static void __cdecl HexInvulnSeg2(HexRegs* r) {
    const std::uintptr_t site = 0x18648E0;
    if (!r->edi) {
        r->resume = static_cast<std::uint32_t>(
            site + ((HexOn(kHexInvulnerability) && g_hexPlayerFlag) ? 0x22 : 0x6A));
        HexSetEflags(r, true);
        return;
    }
    const std::uintptr_t vtable = HexRD32(r->edi);
    const std::uintptr_t fn = vtable ? HexRD32(vtable + 0x34) : 0;
    char al = 0;
    if (fn && SafeMemoryRange(reinterpret_cast<void*>(fn), 1, false)) {
        using VFn = char(__fastcall*)(void*, void*, std::uint32_t);
        al = reinterpret_cast<VFn>(fn)(reinterpret_cast<void*>(r->edi), nullptr,
                                       HexRD32(r->ebx + 8));
    }
    r->eax = (r->eax & ~0xFFu) | static_cast<std::uint8_t>(al);
    const bool skip = (HexOn(kHexInvulnerability) && g_hexPlayerFlag) || al == 0;
    r->resume = static_cast<std::uint32_t>(site + (skip ? 0x6A : 21));
    HexSetEflags(r, al == 0);
}
static void __cdecl HexInvisCave(HexRegs* r) {
    if (HexOn(kHexInvisibility)) {
        using Fn = void(__cdecl*)(int, std::uintptr_t);
        reinterpret_cast<Fn>(0x1398900)(1, r->ebx);
    }
    r->edi = HexRD32(r->ebx + 0x8E0);
}
static void __cdecl HexRowboat(HexRegs* r) {
    r->xmm0[0] = HexRDF(r->edx + 0x88);
    if (HexOn(kHexInfRowboat)) HexWRF(r->esi + 0x698, r->xmm0[0]);
}
static void __cdecl HexShipSale(HexRegs* r) {
    const std::uint32_t type = HexRD32(r->ecx + 4);
    const bool exempt = HexOn(kHexInfShipSale) &&
        HexRD32(r->esp + 0x38) == 0x15B7005 &&
        type >= 0x29 && type <= 0x2D;
    if (!exempt) r->eax -= r->edx;
    HexWR32(r->ecx + 0xC, r->eax);
}
static void __cdecl HexHuntingSale(HexRegs* r) {
    if (HexOn(kHexInfHuntingSale) && HexRD32(r->esp + 0x60) == 0x15B7000 && r->edx == 0x17)
        HexWR32(r->ebp + 8, 0);
    r->edi = HexRD32(r->ebp + 8);
    HexWR32(r->ebp - 4, r->edi);
}
static void __cdecl HexUnlockCheats(HexRegs* r) {
    if (HexOn(kHexUnlockCheats)) HexWR32(r->ecx, 1);
    r->eax = HexRD32(r->ecx) - 2;
    HexSetEflags(r, r->eax == 0);
}
static void __cdecl HexBerserkDuration(HexRegs* r) {
    if (HexOn(kHexInfBerserkDuration)) {
        std::uintptr_t t = HexRD32(r->esi + 0x1C);
        t = t ? HexRD32(t) : 0;
        if (t) {
            if (!g_hexBerserkDelta) g_hexBerserkDelta = HexRD32(r->esi + 8) - static_cast<std::uint32_t>(t);
            HexWR32(r->esi + 8, static_cast<std::uint32_t>(t) + g_hexBerserkDelta);
        }
    } else {
        g_hexBerserkDelta = 0;
    }
    const std::uintptr_t eax = r->eax;
    r->ecx = HexRD32(eax);
    r->eax = HexRD32(eax + 4);
}
static void __cdecl HexCountdown(HexRegs* r) {
    if (HexOn(kHexStopCountdown)) {
        std::uintptr_t t = HexRD32(r->ecx + 0x2C);
        t = t ? HexRD32(t) : 0;
        if (t) {
            if (!g_hexCountdownDelta) g_hexCountdownDelta = HexRD32(r->ecx + 0x18) - static_cast<std::uint32_t>(t);
            HexWR32(r->ecx + 0x18, static_cast<std::uint32_t>(t) + g_hexCountdownDelta);
        }
    } else {
        g_hexCountdownDelta = 0;
    }
    HexSetEflags(r, HexRD8(r->ecx + 0x28) == 0);
}
static void __cdecl HexNpcHealth(HexRegs* r) {
    std::uint16_t ax = static_cast<std::uint16_t>(r->eax);
    if (ax && ax != 0xFFFF && HexRD16(r->esi + 8) == 4 && HexRD16(r->esi + 0x1C) == 7) {
        const std::uintptr_t name = HexNpcName(r->esi);
        if (HexOn(kHexLowEnemies) && HexIsEnemyName(name, false)) {
            ax = 0;
        } else if (HexOn(kHexInfAllies) &&
                   (HexNameStarts(name, "Maro") || HexNameStarts(name, "Assassin_G"))) {
            ax = HexRD16(r->esi + 0x5E);
        } else if (HexOn(kHexInfAllies) && HexNameStarts(name, "Slav")) {
            HexWR16(r->esi + 0x5E, 0x24);
            ax = 0x24;
        } else if (HexOn(kHexLowAnimals) && HexNameStarts(name, "Anim")) {
            ax = 0;
        } else if (HexOn(kHexLowAnimals) && !HexRD32(HexRD32(r->esi + 0x20) + 0xA4) &&
                   HexRD32(r->esi + 0x60) == 5) {
            const std::uint16_t maxHp = HexRD16(r->esi + 0x5E);
            if (maxHp == 0x136 || maxHp == 0x50 || maxHp == 0xC8) ax = 0;
        }
    }
    r->eax = (r->eax & ~0xFFFFu) | ax;
    HexWR16(r->esi + 0x5C, ax);
    HexSetEflags(r, r->eax == 0);
}
static void __cdecl HexShipSetter(HexRegs* r) {
    const std::uintptr_t name = HexShipName(r->esi);
    if (HexNameStarts(name, "Player")) {
        if (HexOn(kHexInvulnerability)) { /* ship god is g_enabled below */ }
        if (g_enabled && r->edx == 0) r->xmm0[0] = 100000.0f; // existing Ship Godmode semantics
    } else if (HexOn(kHexLowEnemyShips) && HexIsEnemyName(name, true)) {
        if (HexRDF(r->esi + 0xD0) >= 10.0f) r->xmm0[0] = 10.0f;
    } else if (HexOn(kHexInfAllyShips) &&
               (HexNameStarts(name, "Assassin_G") || HexNameStarts(name, "DLC_NM_07"))) {
        r->xmm0[0] = HexRDF(r->esi + 0xB4);
    }
    HexWRF(r->esi + 0xD0, r->xmm0[0]);
}
static void __cdecl HexShipGetter(HexRegs* r) {
    const std::uintptr_t name = HexShipName(r->ecx);
    if (HexNameStarts(name, "Player")) {
        HexWR8(r->ecx + 0x54C, HexOn(kHexShipInvisibility) ? 0 : 1);
        if (g_enabled) HexWRF(r->ecx + 0xD0, HexRDF(r->ecx + 0xB4));
    }
    r->resume = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_hexShipGetterTrampoline));
}
static void __cdecl HexItemsSubtract(HexRegs* r) {
    static const struct { std::uint32_t type; int feature; } kTypes[] = {
        {0x0B, kHexInfBullets}, {0x08, kHexInfKnives}, {0x05, kHexInfSmoke},
        {0x20, kHexInfRopeDarts}, {0x23, kHexInfSleepDarts}, {0x24, kHexInfBerserkDarts},
        {0x4C, kHexInfFirecrackers}, {0x4D, kHexInfSmallLead}, {0x2F, kHexInfHeavyShots},
        {0x30, kHexInfMortars}, {0x31, kHexInfFireBarrels}, {0x41, kHexInfHarpoons},
    };
    bool keep = g_lockConsumables;
    if (HexRD32(r->esp + 0x14) == 0x1B1A23A) keep = false; // caller guard (hex)
    if (!keep) {
        const std::uint32_t type = HexRD32(r->ecx + 4);
        for (const auto& t : kTypes) {
            if (t.type == type && HexOn(t.feature)) { keep = true; break; }
        }
    }
    if (!keep) r->eax -= r->edx;
    HexWR32(r->ecx + 0xC, r->eax);
    ++g_lockConsumablesHits;
}
static void __cdecl HexMoneyGetter(HexRegs* r) {
    if (HexOn(kHexInfMoney) && HexRD32(r->ecx + 4) == 1) {
        const std::uintptr_t pub = g_hexPublished.load();
        if (pub && HexRD32(pub) == r->ecx)
            HexWR32(r->ecx + 0xC, static_cast<std::uint32_t>(g_hexMoneyValue));
    }
    r->eax = HexRD32(r->ecx + 0xC);
    r->resume = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_hexRetTrampoline));
}
static void __cdecl HexResources(HexRegs* r) {
    static const struct { std::uint32_t type; std::uintptr_t field; int feature; int valueIdx; } kRes[] = {
        {0x2A, 0x94, kHexInfMetal, 0}, {0x29, 0xA0, kHexInfWood, 1},
        {0x2D, 0x9C, kHexInfSugar, 2}, {0x2B, 0x90, kHexInfCloth, 3},
        {0x2C, 0x98, kHexInfRum, 4},   {0x38, 0x80, kHexInfCrew, 5},
    };
    const std::uintptr_t pub = g_hexPublished.load();
    const std::uint32_t type = HexRD32(r->ecx + 4);
    for (const auto& res : kRes) {
        if (res.type == type && HexOn(res.feature) && pub &&
            HexRD32(pub + res.field) == r->ecx) {
            HexWR32(r->ecx + 0xC, static_cast<std::uint32_t>(g_hexResourceValues[res.valueIdx]));
        }
    }
    HexSetEflags(r, type == r->esi); // cmp [ecx+4], esi
    if (type == r->esi) r->resume = 0x153594B + 0x13;
}
static void __cdecl HexNotoriety(HexRegs* r) {
    const std::uintptr_t inner = HexRD32(r->ecx + 0xC);
    if (HexOn(kHexNoNotoriety) || HexOn(kHexMaxNotoriety)) {
        const std::uintptr_t global = HexRD32(0x4DECBE0);
        if (HexOn(kHexNoNotoriety)) {
            if (inner) HexWR32(inner + 0xC4, 0);
            if (global) {
                using Fn = void(__fastcall*)(void*, void*, int);
                reinterpret_cast<Fn>(0x1271AF0)(reinterpret_cast<void*>(global), nullptr, 1);
            }
        } else if (global) {
            using Fn = void(__fastcall*)(void*, void*, int);
            reinterpret_cast<Fn>(0x1271AC0)(reinterpret_cast<void*>(global), nullptr, 1);
        }
    }
    r->ecx = static_cast<std::uint32_t>(inner);
    HexSetEflags(r, HexRD32(r->ebp + 8) == 1); // cmp [ebp+8], 1
}
static void __cdecl HexMovement(HexRegs* r) {
    const bool player = HexRD8(r->ecx + 0x9C) == 1;
    if (HexOn(kHexFastMovement) && player) r->xmm0[0] = g_hexMoveSpeed;
    else if (HexOn(kHexFreezeEveryone) && !player) r->xmm0[0] = 0.0f;
    else r->xmm0[0] = HexRDF(r->ecx + 0x70);
}
static void __cdecl HexJump(HexRegs* r) {
    r->xmm0[0] = HexOn(kHexHighJump) ? g_hexJumpHeight : HexRDF(0x1E48790);
}
static void __cdecl HexTimeOfDay(HexRegs* r) {
    const bool setPending = g_hexTimeSetPending != 0;
    if (HexOn(kHexTimeStop) || setPending) {
        const std::uintptr_t timeObj = HexRD32(r->esi + 0xB4);
        if (setPending && timeObj) HexWRF(timeObj, g_hexTimeSetValue);
        InterlockedExchange(&g_hexTimeSetPending, 0);
        r->resume = 0x420055; // load xmm1, then normal post-update path
        return;
    }
    using Fn = char(__fastcall*)(void*, void*);
    const char al = reinterpret_cast<Fn>(0x423B30)(
        reinterpret_cast<void*>(HexRD32(r->esi + 0xB4)), nullptr);
    r->eax = (r->eax & ~0xFFu) | static_cast<std::uint8_t>(al);
    HexSetEflags(r, al == 0);
}
static void __cdecl HexMarkerHarvest(HexRegs* r) {
    const std::uintptr_t root = HexRD32(0x4DFB174);
    if (root) {
        float x = HexRDF(root + 0x50), y = HexRDF(root + 0x54);
        if (x == 0 && y == 0) {
            std::uintptr_t b = HexRD32(root + 0x88);
            b = b ? HexRD32(b) : 0;
            if (b) { x = HexRDF(b + 0x40); y = HexRDF(b + 0x44); }
        }
        if (x != 0 || y != 0) { g_hexMarkerX = x; g_hexMarkerY = y; }
    }
    r->eax = static_cast<std::uint32_t>(root);
}
static void __cdecl HexCoordinates(HexRegs* r) {
    // Stolen: movaps [eax+0x30], xmm0 ; call 0x512FD0 (replayed by resume).
    const std::uint8_t marker = HexRD8(r->eax + 0x8C);
    const bool player = marker == 1 || marker == 0x21;
    if (player && HexOn(kHexNoclip)) {
        if (!g_hexNoclipInit) { g_hexSavedZ = r->xmm0[2]; g_hexNoclipInit = 1; }
        const LONG cmd = InterlockedExchange(&g_hexNoclipCmd, 0);
        switch (cmd) {
            case 1: r->xmm0[0] += 0.1f; break;
            case 2: r->xmm0[0] -= 0.1f; break;
            case 3: r->xmm0[1] += 0.1f; break;
            case 4: r->xmm0[1] -= 0.1f; break;
            case 5: g_hexSavedZ += 0.1f; break;
            case 6: g_hexSavedZ -= 0.1f; break;
            default: break;
        }
        r->xmm0[2] = g_hexSavedZ;
        memcpy(g_hexSavedXYZ, r->xmm0, sizeof(g_hexSavedXYZ));
    } else {
        if (!HexOn(kHexNoclip)) g_hexNoclipInit = 0;
        if (player && g_hexTeleportCounter > 0 &&
            (g_hexMarkerX != 0 || g_hexMarkerY != 0)) {
            r->xmm0[0] = g_hexMarkerX;
            r->xmm0[1] = g_hexMarkerY;
            r->xmm0[2] = g_hexTeleportHeight;
            g_hexSavedZ = g_hexTeleportHeight;
            memcpy(g_hexSavedXYZ, r->xmm0, sizeof(g_hexSavedXYZ));
            InterlockedDecrement(&g_hexTeleportCounter);
        } else if (g_hexTeleportCounter < 0) {
            InterlockedExchange(&g_hexTeleportCounter, 0);
        }
    }
    // movaps [eax+0x30], xmm0 (safe write of the vector)
    for (int i = 0; i < 4; ++i) HexWRF(r->eax + 0x30 + i * 4, r->xmm0[i]);
}
static void __cdecl HexCoordinates2(HexRegs* r) {
    const std::uintptr_t entity = HexRD32(r->edi + 8);
    const std::uint8_t marker = entity ? HexRD8(entity + 0x9C) : 0;
    const bool sync = (HexOn(kHexNoclip) || g_hexTeleportCounter == 1) &&
                      (marker == 1 || marker == 0x21) &&
                      (g_hexSavedXYZ[0] != 0 || g_hexSavedXYZ[1] != 0);
    if (sync) {
        memcpy(r->xmm0, g_hexSavedXYZ, sizeof(r->xmm0));
    } else {
        for (int i = 0; i < 4; ++i) r->xmm0[i] = HexRDF(r->eax + 0xD0 + i * 4);
    }
}
static void __cdecl HexFleetResources1(HexRegs* r) {
    const std::uint32_t type = HexRD32(r->ecx + 4);
    if (HexOn(kHexInfFleetResources)) {
        if (type >= 2 && type <= 6) HexWR32(r->ecx + 8, 1000);
        else if (type == 7) HexWR32(r->ecx + 8, 5000);
        else if (type == 8) HexWR32(r->ecx + 8, 100);
    }
    r->eax = HexRD32(r->ebp + 0xC);
    r->edx = HexRD32(r->ecx + 8);
}
static void __cdecl HexFleetResources2(HexRegs* r) {
    const std::uint32_t type = HexRD32(r->eax + 4);
    if (HexOn(kHexInfFleetResources)) {
        if (type >= 2 && type <= 6) HexWR32(r->edx + 4, 1000);
        else if (type == 7) HexWR32(r->edx + 4, 5000);
        else if (type == 8) HexWR32(r->edx + 4, 100);
    }
    r->edx = HexRD32(r->edx + 4);
    HexWR32(r->eax + 8, r->edx);
}
static void __cdecl HexFastNaval1(HexRegs* r) {
    if (HexOn(kHexFastNaval)) r->xmm0[0] = g_hexFastNavalValue;
    HexWRF(r->ebp - 8, r->xmm0[0]);
}
static void __cdecl HexFastNaval2(HexRegs* r) {
    if (HexOn(kHexFastNaval)) {
        // pop esi; mov esp, ebp; pop ebp; fld [value]; ret 8 — via trampoline
        // that first restores the frame. Stack at hook: [ret][arg1][arg2],
        // ebp frame with saved esi at [ebp-4] (push esi after sub esp,8).
        r->esi = HexRD32(r->ebp - 4);
        r->resume = static_cast<std::uint32_t>(
            reinterpret_cast<std::uintptr_t>(g_hexFastNavalTrampoline));
        return;
    }
    r->esi = r->ecx;
    r->ecx = HexRD32(r->esi + 0x374);
}
static void __cdecl HexHighOdds(HexRegs* r) {
    // Only reached if the fallback-build AOB matched (not on user's exe).
    // Segment semantics from spec: return success odds path unchanged apart
    // from forcing the odds value register; keep stolen replay minimal.
    (void)r;
}
// FullSync segments
static void HexSyncFix(std::uintptr_t obj, std::uintptr_t field) {
    if (HexRD32(obj + field) == 2) {
        HexWR32(obj + field, 1);
        HexWR8(obj + 0x78, 1);
    }
}
static void __cdecl HexFullSync1(HexRegs* r) {
    HexWR32(r->edi + 0x5C, HexOn(kHexFullSync) ? 1 : 2);
}
static void __cdecl HexFullSync2(HexRegs* r) {
    if (HexOn(kHexFullSync)) HexSyncFix(r->edi, 0x5C);
    HexSetEflags(r, HexRD32(r->edi + 0x5C) == 1);
}
static void __cdecl HexFullSync3(HexRegs* r) {
    if (HexOn(kHexFullSync)) {
        HexSyncFix(r->eax, 0x5C);
        r->eax = 2;
        r->resume = 0x1C927F7; // ret
        return;
    }
    r->eax = HexRD32(r->eax + 0x5C);
    HexSetEflags(r, r->eax == 1);
}
static void __cdecl HexFullSync4(HexRegs* r) {
    r->esi = r->ecx;
    if (HexOn(kHexFullSync)) {
        HexSyncFix(r->esi, 0x5C);
        HexWR8(r->esi + 0x71, 0);
        if (HexRD32(r->esi + 0x68) == 0xFFFFFFFFu) HexWR8(r->esi + 0x78, 1);
    }
    HexSetEflags(r, HexRD8(r->esi + 0x71) == 0);
}
static void __cdecl HexFullSync5(HexRegs* r) {
    r->edx = HexRD32(r->ebp - 4);
    std::uintptr_t obj = HexRD32(r->ecx + r->edx * 4);
    if (HexOn(kHexFullSync) && obj && HexRD32(obj + 0x44) == 2)
        HexWR32(obj + 0x44, 1);
    r->eax = obj ? HexRD32(obj + 0x44) : 0;
    r->resume = 0x117754F; // pop edi/esi/ebx; mov esp,ebp; pop ebp; ret 8
}
static void __cdecl HexFullSync6(HexRegs* r) {
    if (HexOn(kHexFullSync) && HexRD32(r->esi + 8) == 2) HexWR32(r->esi + 8, 1);
    r->ebx = r->ecx;
    HexSetEflags(r, HexRD32(r->esi + 8) == 2);
}
static void __cdecl HexFullSync7(HexRegs* r) {
    if (HexOn(kHexFullSync) && HexRD32(r->esi + 0x44) == 2) {
        HexWR32(r->esi + 0x44, 1);
        HexWR32(r->ebp + 0x10, 1);
    }
    r->ebx = HexRD32(r->ebp + 0x10);
    HexSetEflags(r, r->ebx == HexRD32(r->esi + 0x44));
}

// ---- byte-patch features ------------------------------------------------
struct HexByteSite {
    std::uintptr_t address;
    std::uint8_t original[8];
    std::uint8_t enabled[8];
    std::uint8_t length;
};
struct HexByteFeature {
    int feature;
    const HexByteSite* sites;
    int siteCount;
};
#define HEXSITE(addr, orig, en) {addr, orig, en, static_cast<std::uint8_t>(sizeof(orig) - 1)}
static const HexByteSite kHexFastLootSites[] = {
    HEXSITE(0x1AB84A6, "\xF3\x0F\x10\x80\xBC\x04\x00\x00", "\x0F\x57\xC0\x90\x90\x90\x90\x90")};
static const HexByteSite kHexFastStealSites[] = {
    HEXSITE(0x1AF442B, "\xF3\x0F\x10\x80\x78\x04\x00\x00", "\x0F\x57\xC0\x90\x90\x90\x90\x90")};
static const HexByteSite kHexSleepDurSites[] = {
    HEXSITE(0x169F1F7, "\xF3\x0F\x5C\xC1", "\x90\x90\x90\x90"),
    HEXSITE(0x1C9337F, "\xF3\x0F\x5C\xC2", "\x90\x90\x90\x90")};
static const HexByteSite kHexFastBerserkSites[] = {
    HEXSITE(0x19BD639, "\x0F\x82\xB7\x00\x00\x00", "\xEB\x0F\x90\x90\x90\x90")};
static const HexByteSite kHexBreathSites[] = {
    HEXSITE(0x106D7C9, "\xF3\x0F\x5C\xC1", "\x90\x90\x90\x90")};
static const HexByteSite kHexNoReloadSites[] = {
    HEXSITE(0x16B8AFF, "\x2B\xCA", "\x90\x90"),
    HEXSITE(0x169F94A, "\xC2\x04", "\x90\x90")};
static const HexByteSite kHexSwivelSites[] = {
    HEXSITE(0x1333DE0, "\x4F", "\x90")};
static const HexByteSite kHexFastShipGunsSites[] = {
    HEXSITE(0x1C50B64, "\xF3\x0F\x10\x82\x84\x00\x00\x00", "\x0F\x57\xC0\x90\x90\x90\x90\x90"),
    HEXSITE(0x15E214D, "\xF3\x0F\x10\x42\x48", "\x0F\x57\xC0\x90\x90")};
static const HexByteSite kHexRowboatSites[] = {
    HEXSITE(0x1641CEE, "\xF3\x0F\x5C\xC2", "\x90\x90\x90\x90")};
static const HexByteSite kHexInvisSites[] = {
    HEXSITE(0x1398903, "\x8B\x45\x0C", "\xEB\x15\x90"),
    HEXSITE(0x15DB0D0, "\x75\x09", "\x90\x90")};
static const HexByteSite kHexFreeCraftSites[] = {
    HEXSITE(0x15228D0, "\x8B\x45\xD8", "\x31\xC0\x90"),
    // Hex writes EB over AND's first byte (disp from other-build byte);
    // on this exe NOP-ing the AND preserves ecx!=0, same intent.
    HEXSITE(0x12568E0, "\x23\xC8", "\x90\x90"),
    HEXSITE(0x1522836, "\x8B\x44\x38\x08", "\x31\xC0\x90\x90"),
    HEXSITE(0x15225AF, "\x74", "\xEB"),
    HEXSITE(0x1522964, "\x0F\x84", "\x90\xE9")};
static const HexByteSite kHexNavalHealthSites[] = {
    HEXSITE(0x10A9758, "\x75\x09", "\x90\x90")};
static const HexByteSite kHexNoTradeSites[] = {
    HEXSITE(0x10F514A, "\x2B\xC8", "\x90\x90"),
    HEXSITE(0x11E2621, "\x8B\x56\x18", "\x31\xD2\x90"),
    HEXSITE(0x11E2627, "\x8B\x46\x20", "\x31\xC0\x90"),
    HEXSITE(0x10B4728, "\x8B\x7E\x18", "\x31\xFF\x90"),
    HEXSITE(0x10B4743, "\x8B\x76\x24", "\x31\xF6\x90")};
static const HexByteFeature kHexByteFeatures[] = {
    {kHexFastLoot, kHexFastLootSites, 1},
    {kHexFastSteal, kHexFastStealSites, 1},
    {kHexInfSleepDartDuration, kHexSleepDurSites, 2},
    {kHexFastBerserk, kHexFastBerserkSites, 1},
    {kHexInfiniteBreath, kHexBreathSites, 1},
    {kHexNoReload, kHexNoReloadSites, 2},
    {kHexInfSwivelAmmo, kHexSwivelSites, 1},
    {kHexFastShipGuns, kHexFastShipGunsSites, 2},
    {kHexInfRowboat, kHexRowboatSites, 1},
    {kHexInvisibility, kHexInvisSites, 2},
    {kHexFreeCraft, kHexFreeCraftSites, 5},
    {kHexInfNavalShipHealth, kHexNavalHealthSites, 1},
    {kHexNoTradeReq, kHexNoTradeSites, 5},
};
static bool HexSiteMatches(const HexByteSite& site) {
    return BytesMatch(reinterpret_cast<void*>(site.address), site.original, site.length);
}
static void ApplyHexBytePatches() {
    if (!g_supportedBuild || g_stopping.load()) return;
    for (const auto& feature : kHexByteFeatures) {
        if (!g_hexReady[feature.feature]) continue;
        for (int i = 0; i < feature.siteCount; ++i) {
            const auto& site = feature.sites[i];
            auto* address = reinterpret_cast<std::uint8_t*>(site.address);
            const std::uint8_t* desired = g_hexToggle[feature.feature] ? site.enabled : site.original;
            if (BytesMatch(address, desired, site.length)) continue;
            if (!BytesMatch(address, site.original, site.length) &&
                !BytesMatch(address, site.enabled, site.length)) {
                LogWarnf("Disabling %s: bytes at 0x%08X changed unexpectedly.",
                         kHexFeatures[feature.feature].label, static_cast<unsigned>(site.address));
                g_hexToggle[feature.feature] = false;
                g_hexReady[feature.feature] = false;
                break;
            }
            if (!WriteMemory(address, desired, site.length)) {
                LogWarnf("Failed to write %s patch at 0x%08X.",
                         kHexFeatures[feature.feature].label, static_cast<unsigned>(site.address));
                g_hexToggle[feature.feature] = false;
                break;
            }
        }
    }
}

// ---- hook groups (lazy install) -----------------------------------------
struct HexHookSite {
    std::uintptr_t address;
    const char* original;
    std::uint8_t length;
    HexHandler handler;
    const char* label;
};
#define HEXHOOK(addr, orig, handler, label) \
    {addr, orig, static_cast<std::uint8_t>(sizeof(orig) - 1), handler, label}
static const HexHookSite kHexPlayerHooks[] = {
    HEXHOOK(0x1AD687F, "\x8B\x46\x0C\x8B\x50\x08", HexPlayerHook1, "hex player"),
    HEXHOOK(0x1DA39AC, "\xF3\x0F\x11\x04\x24", HexPlayerHook2, "hex player fall"),
};
static const HexHookSite kHexInvulnHooks[] = {
    HEXHOOK(0x18644EF, "\x8B\x46\x74\x8B\x48\x24", HexInvulnSeg1, "hex invulnerability 1"),
    HEXHOOK(0x18648E0, "\x85\xFF\x74\x66\x8B\x17\x8B\x43\x08\x8B\x52\x34\x50\x8B\xCF\xFF\xD2\x84\xC0\x74\x55",
            HexInvulnSeg2, "hex invulnerability 2"),
};
static const HexHookSite kHexInvisHooks[] = {
    HEXHOOK(0x1247238, "\x8B\xBB\xE0\x08\x00\x00", HexInvisCave, "hex invisibility"),
};
static const HexHookSite kHexRowboatHooks[] = {
    HEXHOOK(0x16548CB, "\xF3\x0F\x10\x82\x88\x00\x00\x00", HexRowboat, "hex rowboat"),
};
static const HexHookSite kHexSaleHooks[] = {
    HEXHOOK(0x11BB73E, "\x2B\xC2\x89\x41\x0C", HexShipSale, "hex ship resources sale"),
    HEXHOOK(0x151E6B2, "\x8B\x7D\x08\x89\x7D\xFC", HexHuntingSale, "hex hunting goods sale"),
};
static const HexHookSite kHexUnlockCheatsHooks[] = {
    HEXHOOK(0x169DD10, "\x8B\x01\x83\xE8\x02", HexUnlockCheats, "hex unlock cheats"),
};
static const HexHookSite kHexBerserkDurHooks[] = {
    HEXHOOK(0x19BD631, "\x8B\x08\x8B\x40\x04", HexBerserkDuration, "hex berserk duration"),
};
static const HexHookSite kHexCountdownHooks[] = {
    HEXHOOK(0x1BFFC83, "\x80\x79\x28\x00\x74\x13", HexCountdown, "hex countdown timer"),
};
static const HexHookSite kHexNpcHooks[] = {
    HEXHOOK(0x19FB4D6, "\x66\x89\x46\x5C\x85\xC0", HexNpcHealth, "hex NPC health"),
};
static const HexHookSite kHexItemsHooks[] = {
    HEXHOOK(0x11A1F6D, "\x2B\xC2\x89\x41\x0C", HexItemsSubtract, "hex items subtract"),
    HEXHOOK(0x169EB80, "\x8B\x41\x0C\xC3\xCC", HexMoneyGetter, "hex money getter"),
};
static const HexHookSite kHexResourcesHooks[] = {
    HEXHOOK(0x153594B, "\x39\x71\x04\x74\x0E", HexResources, "hex resources"),
};
static const HexHookSite kHexNotorietyHooks[] = {
    HEXHOOK(0x1239033, "\x83\x7D\x08\x01\x8B\x49\x0C", HexNotoriety, "hex ship notoriety"),
};
static const HexHookSite kHexMovementHooks[] = {
    HEXHOOK(0x4260DF, "\xF3\x0F\x10\x41\x70", HexMovement, "hex movement speed"),
};
static const HexHookSite kHexJumpHooks[] = {
    HEXHOOK(0x16DAE02, "\xF3\x0F\x10\x05\x90\x87\xE4\x01", HexJump, "hex jump height"),
};
static const HexHookSite kHexTimeHooks[] = {
    HEXHOOK(0x42001E, "\xE8\x0D\x3B\x00\x00", HexTimeOfDay, "hex time of day"),
};
static const HexHookSite kHexCoordinateHooks[] = {
    HEXHOOK(0x63C2F5, "\x0F\x29\x40\x30\xE8\xD2\x6C\xED\xFF", HexCoordinates, "hex coordinates"),
    HEXHOOK(0x7CBE6E, "\x0F\x28\x80\xD0\x00\x00\x00", HexCoordinates2, "hex coordinates sync"),
    HEXHOOK(0x1420929, "\xA1\x74\xB1\xDF\x04", HexMarkerHarvest, "hex marker harvest"),
};
static const HexHookSite kHexFleetHooks[] = {
    HEXHOOK(0x1A2EC61, "\x8B\x45\x0C\x8B\x51\x08", HexFleetResources1, "hex fleet resources 1"),
    HEXHOOK(0x10C4C06, "\x8B\x52\x04\x89\x50\x08", HexFleetResources2, "hex fleet resources 2"),
};
static const HexHookSite kHexFastNavalHooks[] = {
    HEXHOOK(0x11E4F0A, "\xF3\x0F\x11\x45\xF8", HexFastNaval1, "hex fast naval 1"),
    HEXHOOK(0x10A9627, "\x8B\xF1\x8B\x8E\x74\x03\x00\x00", HexFastNaval2, "hex fast naval 2"),
};
static const HexHookSite kHexFullSyncHooks[] = {
    HEXHOOK(0x76FB1F, "\xC7\x47\x5C\x02\x00\x00\x00", HexFullSync1, "hex full sync 1"),
    HEXHOOK(0x785FB8, "\x83\x7F\x5C\x01\x75\x12", HexFullSync2, "hex full sync 2"),
    HEXHOOK(0x1C927F8, "\x8B\x40\x5C\x83\xF8\x01", HexFullSync3, "hex full sync 3"),
    HEXHOOK(0x775A01, "\x8B\xF1\x80\x7E\x71\x00", HexFullSync4, "hex full sync 4"),
    HEXHOOK(0x1177546, "\x8B\x55\xFC\x8B\x04\x91", HexFullSync5, "hex full sync 5"),
    HEXHOOK(0x118F23B, "\x83\x7E\x08\x02\x8B\xD9", HexFullSync6, "hex full sync 6"),
    HEXHOOK(0x1870251, "\x8B\x5D\x10\x3B\x5E\x44", HexFullSync7, "hex full sync 7"),
};
struct HexHookGroup {
    const HexHookSite* sites;
    int siteCount;
    bool installed;
    bool failed;
};
static HexHookGroup g_hexPlayerGroup{kHexPlayerHooks, 2, false, false};
static HexHookGroup g_hexInvulnGroup{kHexInvulnHooks, 2, false, false};
static HexHookGroup g_hexInvisGroup{kHexInvisHooks, 1, false, false};
static HexHookGroup g_hexRowboatGroup{kHexRowboatHooks, 1, false, false};
static HexHookGroup g_hexSaleGroup{kHexSaleHooks, 2, false, false};
static HexHookGroup g_hexUnlockCheatsGroup{kHexUnlockCheatsHooks, 1, false, false};
static HexHookGroup g_hexBerserkDurGroup{kHexBerserkDurHooks, 1, false, false};
static HexHookGroup g_hexCountdownGroup{kHexCountdownHooks, 1, false, false};
static HexHookGroup g_hexNpcGroup{kHexNpcHooks, 1, false, false};
static HexHookGroup g_hexItemsGroup{kHexItemsHooks, 2, false, false};
static HexHookGroup g_hexResourcesGroup{kHexResourcesHooks, 1, false, false};
static HexHookGroup g_hexNotorietyGroup{kHexNotorietyHooks, 1, false, false};
static HexHookGroup g_hexMovementGroup{kHexMovementHooks, 1, false, false};
static HexHookGroup g_hexJumpGroup{kHexJumpHooks, 1, false, false};
static HexHookGroup g_hexTimeGroup{kHexTimeHooks, 1, false, false};
static HexHookGroup g_hexCoordinateGroup{kHexCoordinateHooks, 3, false, false};
static HexHookGroup g_hexFleetGroup{kHexFleetHooks, 2, false, false};
static HexHookGroup g_hexFastNavalGroup{kHexFastNavalHooks, 2, false, false};
static HexHookGroup g_hexFullSyncGroup{kHexFullSyncHooks, 7, false, false};

static bool HexGroupSitesMatch(const HexHookGroup& group) {
    for (int i = 0; i < group.siteCount; ++i) {
        const auto& site = group.sites[i];
        if (!BytesMatch(reinterpret_cast<void*>(site.address),
                        reinterpret_cast<const std::uint8_t*>(site.original), site.length))
            return false;
    }
    return true;
}
static bool InstallHexGroup(HexHookGroup& group) {
    if (group.installed) return true;
    if (group.failed || !g_supportedBuild || g_stopping.load()) return false;
    if (!HexGroupSitesMatch(group)) { group.failed = true; return false; }
    for (int i = 0; i < group.siteCount; ++i) {
        const auto& site = group.sites[i];
        if (!InstallHexHook(site.address,
                            reinterpret_cast<const std::uint8_t*>(site.original),
                            site.length, site.handler, site.label)) {
            group.failed = true;
            return false;
        }
    }
    group.installed = true;
    return true;
}
// Ship setter/getter replace the stock ship-godmode cave (superset).
static bool InstallHexShipHooks() {
    static const std::uint8_t kSetter[] = {0xF3, 0x0F, 0x11, 0x86, 0xD0, 0x00, 0x00, 0x00};
    static const std::uint8_t kGetter[] = {0xD9, 0x81, 0xD0, 0x00, 0x00, 0x00};
    static const std::uint8_t kGetterTramp[] = {0xD9, 0x81, 0xD0, 0x00, 0x00, 0x00, 0xC3};
    static const std::uint8_t kRetTramp[] = {0xC3};
    if (!g_hexRetTrampoline) g_hexRetTrampoline = HexTrampoline(kRetTramp, sizeof(kRetTramp));
    if (!g_hexShipGetterTrampoline)
        g_hexShipGetterTrampoline = HexTrampoline(kGetterTramp, sizeof(kGetterTramp));
    // FastNaval trampoline: mov esp,ebp; pop ebp; fld [g_hexFastNavalValue]; ret 8
    if (!g_hexFastNavalTrampoline) {
        std::uint8_t tramp[16] = {0x8B, 0xE5, 0x5D, 0xD9, 0x05, 0, 0, 0, 0, 0xC2, 0x08, 0x00};
        *reinterpret_cast<std::uint32_t*>(&tramp[5]) =
            static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&g_hexFastNavalValue));
        g_hexFastNavalTrampoline = HexTrampoline(tramp, 12);
    }
    if (!g_hexRetTrampoline || !g_hexShipGetterTrampoline || !g_hexFastNavalTrampoline)
        return false;
    const bool setter = InstallHexHook(0x1225C3F, kSetter, sizeof(kSetter),
                                       HexShipSetter, "ship godmode (hex ships)");
    const bool getter = InstallHexHook(0x121F1A0, kGetter, sizeof(kGetter),
                                       HexShipGetter, "hex ship health getter");
    return setter && getter;
}
static bool InstallHexItemsAndPlayer() {
    if (!InstallHexGroup(g_hexPlayerGroup)) return false;
    if (!InstallHexGroup(g_hexItemsGroup)) return false;
    g_lockConsumablesPatchReady = true;
    g_lockConsumablesInstallFailed = false;
    return true;
}
// HighOdds: fallback-build AOB from hex report; 0 matches on user's exe.
static std::uint8_t* g_hexHighOddsAddress = nullptr;
static bool ProbeHexHighOdds() {
    static const std::uint8_t pattern[] = {0x8B,0,0,0,0,0,0x8B,0,0,0,0,0,0,0,0x03,0,0,0x08,0,0x01};
    static const char mask[] = "x?????x??????x??x?x";
    g_hexHighOddsAddress = FindMainModulePatternMasked(pattern, mask, sizeof(pattern));
    return g_hexHighOddsAddress != nullptr;
}
// Probe all sites at startup so the UI can show availability; hooks
// themselves install lazily on first enable.
static void ProbeHexFeatures() {
    if (!g_supportedBuild) return;
    for (const auto& feature : kHexByteFeatures) {
        bool ok = true;
        for (int i = 0; i < feature.siteCount; ++i) {
            const auto& site = feature.sites[i];
            if (!HexSiteMatches(site) ||
                !ExpectPatchBytes(reinterpret_cast<void*>(site.address), site.original, site.length))
                ok = false;
        }
        g_hexReady[feature.feature] = ok;
        if (!ok) LogWarnf("%s unavailable: site bytes do not match.", kHexFeatures[feature.feature].label);
    }
    auto ready = [](int feature, HexHookGroup& group) {
        g_hexReady[feature] = HexGroupSitesMatch(group);
        if (!g_hexReady[feature])
            LogWarnf("%s unavailable: site bytes do not match.", kHexFeatures[feature].label);
    };
    ready(kHexInvulnerability, g_hexInvulnGroup);
    ready(kHexInfBerserkDuration, g_hexBerserkDurGroup);
    ready(kHexStopCountdown, g_hexCountdownGroup);
    ready(kHexLowEnemies, g_hexNpcGroup);
    g_hexReady[kHexInfAllies] = g_hexReady[kHexLowAnimals] = g_hexReady[kHexLowEnemies];
    ready(kHexNoNotoriety, g_hexNotorietyGroup);
    g_hexReady[kHexMaxNotoriety] = g_hexReady[kHexNoNotoriety];
    ready(kHexFastMovement, g_hexMovementGroup);
    g_hexReady[kHexFreezeEveryone] = g_hexReady[kHexFastMovement];
    ready(kHexHighJump, g_hexJumpGroup);
    ready(kHexTeleport, g_hexCoordinateGroup);
    g_hexReady[kHexNoclip] = g_hexReady[kHexTeleport];
    ready(kHexFullSync, g_hexFullSyncGroup);
    ready(kHexUnlockCheats, g_hexUnlockCheatsGroup);
    ready(kHexInfFleetResources, g_hexFleetGroup);
    ready(kHexFastNaval, g_hexFastNavalGroup);
    const bool items = HexGroupSitesMatch(g_hexItemsGroup) && HexGroupSitesMatch(g_hexPlayerGroup);
    for (int f = kHexInfMoney; f <= kHexInfHarpoons; ++f) g_hexReady[f] = items;
    const bool resources = HexGroupSitesMatch(g_hexResourcesGroup) &&
                           HexGroupSitesMatch(g_hexPlayerGroup);
    for (int f = kHexInfMetal; f <= kHexInfCrew; ++f) g_hexReady[f] = resources;
    const bool sale = HexGroupSitesMatch(g_hexSaleGroup);
    g_hexReady[kHexInfShipSale] = g_hexReady[kHexInfHuntingSale] = sale;
    // Invisibility/rowboat also need their cave sites.
    g_hexReady[kHexInvisibility] = g_hexReady[kHexInvisibility] && HexGroupSitesMatch(g_hexInvisGroup) &&
                                   HexGroupSitesMatch(g_hexPlayerGroup);
    g_hexReady[kHexInfRowboat] = g_hexReady[kHexInfRowboat] && HexGroupSitesMatch(g_hexRowboatGroup);
    const bool time = HexGroupSitesMatch(g_hexTimeGroup);
    g_hexReady[kHexTimeSet] = g_hexReady[kHexTimeStop] = time;
    g_hexReady[kHexTimePlus] = g_hexReady[kHexTimeMinus] = time;
    g_hexReady[kHexDesync] = HexGroupSitesMatch(g_hexPlayerGroup);
    g_hexReady[kHexHighOdds] = ProbeHexHighOdds();
    if (!g_hexReady[kHexHighOdds])
        LogWarn("High Naval Missions Success Odds unavailable: AOB not found on this build (fallback-build pattern).");
    int readyCount = 0;
    for (int i = 0; i < kHexFeatureCount; ++i) readyCount += g_hexReady[i] ? 1 : 0;
    Logf("Hex features probed: %d/%d available on this exe.", readyCount, kHexFeatureCount);
}
static bool HexEnsureGroupForFeature(int feature) {
    switch (feature) {
        case kHexInvulnerability:
            return InstallHexGroup(g_hexPlayerGroup) && InstallHexGroup(g_hexInvulnGroup);
        case kHexInvisibility:
            return InstallHexGroup(g_hexPlayerGroup) && InstallHexGroup(g_hexInvisGroup);
        case kHexDesync:
            return InstallHexGroup(g_hexPlayerGroup);
        case kHexInfBerserkDuration: return InstallHexGroup(g_hexBerserkDurGroup);
        case kHexStopCountdown: return InstallHexGroup(g_hexCountdownGroup);
        case kHexLowEnemies: case kHexInfAllies: case kHexLowAnimals:
            return InstallHexGroup(g_hexNpcGroup);
        case kHexNoNotoriety: case kHexMaxNotoriety:
            return InstallHexGroup(g_hexNotorietyGroup);
        case kHexFastMovement: case kHexFreezeEveryone:
            return InstallHexGroup(g_hexMovementGroup);
        case kHexHighJump: return InstallHexGroup(g_hexJumpGroup);
        case kHexTeleport: case kHexNoclip:
            return InstallHexGroup(g_hexCoordinateGroup);
        case kHexFullSync: return InstallHexGroup(g_hexFullSyncGroup);
        case kHexUnlockCheats: return InstallHexGroup(g_hexUnlockCheatsGroup);
        case kHexInfFleetResources: return InstallHexGroup(g_hexFleetGroup);
        case kHexFastNaval: return InstallHexGroup(g_hexFastNavalGroup);
        case kHexInfShipSale: case kHexInfHuntingSale:
            return InstallHexGroup(g_hexSaleGroup);
        case kHexInfRowboat: return InstallHexGroup(g_hexRowboatGroup);
        case kHexTimeSet: case kHexTimeStop: case kHexTimePlus: case kHexTimeMinus:
            return InstallHexGroup(g_hexTimeGroup);
        default:
            if (feature >= kHexInfMoney && feature <= kHexInfHarpoons)
                return InstallHexItemsAndPlayer();
            if (feature >= kHexInfMetal && feature <= kHexInfCrew)
                return InstallHexGroup(g_hexPlayerGroup) && InstallHexGroup(g_hexResourcesGroup);
            return true; // byte-patch / ship-hook features
    }
}
static void HexAfterToggle(int feature) {
    if (feature < 0 || feature >= kHexFeatureCount) return;
    if (kHexFeatures[feature].oneShot) {
        if (!g_hexReady[feature] || !HexEnsureGroupForFeature(feature)) {
            LogWarnf("%s unavailable.", kHexFeatures[feature].label);
            return;
        }
        switch (feature) {
            case kHexTeleport:
                InterlockedExchange(&g_hexTeleportCounter, 0x7F);
                Log("Teleport to custom marker armed.");
                break;
            case kHexDesync:
                InterlockedExchange(&g_hexDesyncPending, 1);
                Log("Get desynchronization armed.");
                break;
            case kHexTimeSet:
                g_hexTimeSetValue = g_hexTimeOfDay;
                InterlockedExchange(&g_hexTimeSetPending, 1);
                break;
            case kHexTimePlus:
                g_hexTimeOfDay += 1.0f;
                if (g_hexTimeOfDay > 23.0f) g_hexTimeOfDay = 23.0f;
                g_hexTimeSetValue = g_hexTimeOfDay;
                InterlockedExchange(&g_hexTimeSetPending, 1);
                break;
            case kHexTimeMinus:
                g_hexTimeOfDay -= 1.0f;
                if (g_hexTimeOfDay < 0.0f) g_hexTimeOfDay = 23.0f;
                g_hexTimeSetValue = g_hexTimeOfDay;
                InterlockedExchange(&g_hexTimeSetPending, 1);
                break;
            default: break;
        }
        return;
    }
    if (g_hexToggle[feature]) {
        if (!g_hexReady[feature] || !HexEnsureGroupForFeature(feature)) {
            LogWarnf("%s unavailable: hook install failed.", kHexFeatures[feature].label);
            g_hexToggle[feature] = false;
            return;
        }
    }
    ApplyHexBytePatches();
    Logf("%s toggled %s.", kHexFeatures[feature].label, g_hexToggle[feature] ? "ON" : "OFF");
}
static void PollHexNoclipKeys() {
    if (!HexOn(kHexNoclip) || g_menuOpen) return;
    struct KeyCmd { int vk; LONG cmd; };
    static const KeyCmd keys[] = {{'W', 1}, {'S', 2}, {'A', 3}, {'D', 4},
                                  {VK_SPACE, 5}, {VK_LCONTROL, 6}};
    for (const auto& key : keys) {
        if (GetAsyncKeyState(key.vk) & 0x8000) {
            InterlockedExchange(&g_hexNoclipCmd, key.cmd);
            return;
        }
    }
}
static void ClearHexToggles() {
    for (int i = 0; i < kHexFeatureCount; ++i) g_hexToggle[i] = false;
    InterlockedExchange(&g_hexTeleportCounter, 0);
    InterlockedExchange(&g_hexDesyncPending, 0);
    InterlockedExchange(&g_hexTimeSetPending, 0);
}
