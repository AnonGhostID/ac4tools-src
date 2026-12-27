// Private unity fragment; included by AC4Tools.cpp inside its namespace.
struct ToggleAction {
    const char* id;
    const char* label;
    bool* value;
    bool* ready;
    int hotkey;
    int gamepadHotkey;
    void (*afterToggle)();
};

void AfterNoclipToggle() {
    UpdateNoclipState();
}

void AfterTimeScaleToggle() {
    UpdateTimeScaleInterval();
}

void AfterLockConsumablesToggle() {
    if (!g_lockConsumables) {
        return;
    }
    if (!g_lockConsumablesPatchReady && !InstallLockConsumablesPatch()) {
        g_lockConsumables = false;
        return;
    }
    for (int f = kHexInfBullets; f <= kHexInfHarpoons; ++f) g_hexToggle[f] = false;
}

void AfterFreeCamToggle() {
    g_freeCamActive = false;
    if (!g_freeCamEnabled) {
        return;
    }
    if (!g_freeCamHooksInstalled && !InstallFreeCamPatch()) {
        g_freeCamEnabled = false;
        g_freeCamActive = false;
        return;
    }
}

void AfterNoCannonCooldownToggle();

void AfterStealthModeToggle() {
    ApplyStealthModePatch();
}

void AfterEagleVisionSprintToggle() {
    ApplyEagleVisionSprintPatch();
}

void AfterKillCiviliansNoDesyncToggle() {
    ApplyKillCiviliansNoDesyncPatch();
}

void AfterToggleHoodTrigger() {
    if (!ToggleHood()) {
        LogWarn("Toggle Hood failed: player entity not ready.");
    }
}

void AfterToggleCrouchTrigger() {
    if (!ToggleCrouch()) {
        LogWarn("Toggle Crouch failed: player entity not ready.");
    }
}

static void AfterHex0Toggle() { HexAfterToggle(0); }
static void AfterHex1Toggle() { HexAfterToggle(1); }
static void AfterHex2Toggle() { HexAfterToggle(2); }
static void AfterHex3Toggle() { HexAfterToggle(3); }
static void AfterHex4Toggle() { HexAfterToggle(4); }
static void AfterHex5Toggle() { HexAfterToggle(5); }
static void AfterHex6Toggle() { HexAfterToggle(6); }
static void AfterHex7Toggle() { HexAfterToggle(7); }
static void AfterHex8Toggle() { HexAfterToggle(8); }
static void AfterHex9Toggle() { HexAfterToggle(9); }
static void AfterHex10Toggle() { HexAfterToggle(10); }
static void AfterHex11Toggle() { HexAfterToggle(11); }
static void AfterHex12Toggle() { HexAfterToggle(12); }
static void AfterHex13Toggle() { HexAfterToggle(13); }
static void AfterHex14Toggle() { HexAfterToggle(14); }
static void AfterHex15Toggle() { HexAfterToggle(15); }
static void AfterHex16Toggle() { HexAfterToggle(16); }
static void AfterHex17Toggle() { HexAfterToggle(17); }
static void AfterHex18Toggle() { HexAfterToggle(18); }
static void AfterHex19Toggle() { HexAfterToggle(19); }
static void AfterHex20Toggle() { HexAfterToggle(20); }
static void AfterHex21Toggle() { HexAfterToggle(21); }
static void AfterHex22Toggle() { HexAfterToggle(22); }
static void AfterHex23Toggle() { HexAfterToggle(23); }
static void AfterHex24Toggle() { HexAfterToggle(24); }
static void AfterHex25Toggle() { HexAfterToggle(25); }
static void AfterHex26Toggle() { HexAfterToggle(26); }
static void AfterHex27Toggle() { HexAfterToggle(27); }
static void AfterHex28Toggle() { HexAfterToggle(28); }
static void AfterHex29Toggle() { HexAfterToggle(29); }
static void AfterHex30Toggle() { HexAfterToggle(30); }
static void AfterHex31Toggle() { HexAfterToggle(31); }
static void AfterHex32Toggle() { HexAfterToggle(32); }
static void AfterHex33Toggle() { HexAfterToggle(33); }
static void AfterHex34Toggle() { HexAfterToggle(34); }
static void AfterHex35Toggle() { HexAfterToggle(35); }
static void AfterHex36Toggle() { HexAfterToggle(36); }
static void AfterHex37Toggle() { HexAfterToggle(37); }
static void AfterHex38Toggle() { HexAfterToggle(38); }
static void AfterHex39Toggle() { HexAfterToggle(39); }
static void AfterHex40Toggle() { HexAfterToggle(40); }
static void AfterHex41Toggle() { HexAfterToggle(41); }
static void AfterHex42Toggle() { HexAfterToggle(42); }
static void AfterHex43Toggle() { HexAfterToggle(43); }
static void AfterHex44Toggle() { HexAfterToggle(44); }
static void AfterHex45Toggle() { HexAfterToggle(45); }
static void AfterHex46Toggle() { HexAfterToggle(46); }
static void AfterHex47Toggle() { HexAfterToggle(47); }
static void AfterHex48Toggle() { HexAfterToggle(48); }
static void AfterHex49Toggle() { HexAfterToggle(49); }
static void AfterHex50Toggle() { HexAfterToggle(50); }
static void AfterHex51Toggle() { HexAfterToggle(51); }
static void AfterHex52Toggle() { HexAfterToggle(52); }
static void AfterHex53Toggle() { HexAfterToggle(53); }
static void AfterHex54Toggle() { HexAfterToggle(54); }
static void AfterHex55Toggle() { HexAfterToggle(55); }
static void AfterHex56Toggle() { HexAfterToggle(56); }
static void AfterHex57Toggle() { HexAfterToggle(57); }
static void AfterHex58Toggle() { HexAfterToggle(58); }
static void AfterHex59Toggle() { HexAfterToggle(59); }

ToggleAction g_actions[] = {
    {"ShipGodmode", "Ship Godmode", &g_enabled, &g_shipPatchReady, 0, 0, nullptr},
    {"NoCannonCooldown", "No Cannon Cooldown", &g_noCannonCooldown, &g_noCannonCooldownPatchReady, 0, 0, &AfterNoCannonCooldownToggle},
    {"AllyGodmode", "Ally Godmode", &g_allyGodmode, &g_allyGodmodePatchReady, 0, 0, nullptr},
    {"PlayerGodmode", "Player Godmode", &g_playerGodmode, &g_playerHealthPatchReady, 0, 0, nullptr},
    {"DesynchronizeYourself", "Desynchronize yourself", nullptr, &g_playerHealthPatchReady, 0, 0, &DesynchronizeYourself},
    {"InfiniteBreath", "Infinite Breath", &g_infiniteBreath, &g_infiniteBreathPatchReady, 0, 0, nullptr},
    {"StealthMode", "Stealth Mode", &g_stealthMode, &g_stealthModePatchReady, 0, 0, &AfterStealthModeToggle},
    {"NoReload", "No Reload", &g_noReload, &g_noReloadPatchReady, 0, 0, nullptr},
    {"NoFallDamage", "No Fall Damage", &g_noFallDamage, &g_noFallDamagePatchReady, 0, 0, nullptr},
    {"EagleVisionSprint", "Allow Eagle Vision while sprinting", &g_eagleVisionSprint, &g_eagleVisionSprintPatchReady, 0, 0, &AfterEagleVisionSprintToggle},
    {"KillCiviliansNoDesync", "Kill civilians without desynchronization", &g_killCiviliansNoDesync, &g_killCiviliansNoDesyncPatchReady, 0, 0, &AfterKillCiviliansNoDesyncToggle},
    {"ShowCollectibles", "Show collectibles", &g_showCollectibles, &g_showCollectiblesPatchReady, 0, 0, nullptr},
    {"LockConsumables", "Lock Consumables", &g_lockConsumables, &g_lockConsumablesHotkeyReady, 0, 0, &AfterLockConsumablesToggle},
    {"FreezeMissionTimer", "Freeze Mission Timer", &g_freezeMissionTimer, &g_missionTimersPatchReady, 0, 0, nullptr},
    {"Noclip", "Noclip", &g_noclipEnabled, &g_noclipPatchReady, 0, 0, &AfterNoclipToggle},
    {"TimeScale", "Time Scale", &g_timeScaleEnabled, &g_timeScalePatchReady, 0, 0, &AfterTimeScaleToggle},
    {"ToggleHood", "Toggle Hood", nullptr, &g_toggleHoodReady, 0, 0, &AfterToggleHoodTrigger},
    {"ToggleCrouch", "Toggle Crouch", nullptr, &g_toggleCrouchReady, 0, 0, &AfterToggleCrouchTrigger},
    {"FreeCam", "Free Cam", &g_freeCamEnabled, &g_freeCamHotkeyReady, 0, 0, &AfterFreeCamToggle},
    {"HexInvulnerability", "Invulnerability (hex)", &g_hexToggle[0], &g_hexReady[0], 0, 0, &AfterHex0Toggle},
    {"HexInvisibility", "Invisibility (hex)", &g_hexToggle[1], &g_hexReady[1], 0, 0, &AfterHex1Toggle},
    {"HexFastBodiesLoot", "Fast Bodies Loot", &g_hexToggle[2], &g_hexReady[2], 0, 0, &AfterHex2Toggle},
    {"HexFastSteal", "Fast Steal", &g_hexToggle[3], &g_hexReady[3], 0, 0, &AfterHex3Toggle},
    {"HexInfSleepDartDuration", "Infinite Sleep Dart Duration", &g_hexToggle[4], &g_hexReady[4], 0, 0, &AfterHex4Toggle},
    {"HexInfBerserkDuration", "Infinite Berserk Dart Duration", &g_hexToggle[5], &g_hexReady[5], 0, 0, &AfterHex5Toggle},
    {"HexFastBerserk", "Fast Berserk Dart Effect", &g_hexToggle[6], &g_hexReady[6], 0, 0, &AfterHex6Toggle},
    {"HexInfiniteBreath", "Infinite Breath (hex site)", &g_hexToggle[7], &g_hexReady[7], 0, 0, &AfterHex7Toggle},
    {"HexNoReload", "No Reload (hex sites)", &g_hexToggle[8], &g_hexReady[8], 0, 0, &AfterHex8Toggle},
    {"HexFastMovement", "Fast Movement Speed", &g_hexToggle[9], &g_hexReady[9], 0, 0, &AfterHex9Toggle},
    {"HexFreezeEveryone", "Freeze Everyone In Place", &g_hexToggle[10], &g_hexReady[10], 0, 0, &AfterHex10Toggle},
    {"HexHighJump", "High Jump", &g_hexToggle[11], &g_hexReady[11], 0, 0, &AfterHex11Toggle},
    {"HexTeleportToMarker", "Teleport To Custom Marker", nullptr, &g_hexReady[12], 0, 0, &AfterHex12Toggle},
    {"HexNoclip", "No Clip (hex, WASD/Space/Ctrl)", &g_hexToggle[13], &g_hexReady[13], 0, 0, &AfterHex13Toggle},
    {"HexStopCountdown", "Stop Countdown Timer (hex site)", &g_hexToggle[14], &g_hexReady[14], 0, 0, &AfterHex14Toggle},
    {"HexInfMoney", "Infinite Money", &g_hexToggle[15], &g_hexReady[15], 0, 0, &AfterHex15Toggle},
    {"HexInfBullets", "Infinite Bullets", &g_hexToggle[16], &g_hexReady[16], 0, 0, &AfterHex16Toggle},
    {"HexInfThrowingKnives", "Infinite Throwing Knives", &g_hexToggle[17], &g_hexReady[17], 0, 0, &AfterHex17Toggle},
    {"HexInfSmokeBombs", "Infinite Smoke Bombs", &g_hexToggle[18], &g_hexReady[18], 0, 0, &AfterHex18Toggle},
    {"HexInfRopeDarts", "Infinite Rope Darts", &g_hexToggle[19], &g_hexReady[19], 0, 0, &AfterHex19Toggle},
    {"HexInfSleepDarts", "Infinite Sleep Darts", &g_hexToggle[20], &g_hexReady[20], 0, 0, &AfterHex20Toggle},
    {"HexInfBerserkDarts", "Infinite Berserk Darts", &g_hexToggle[21], &g_hexReady[21], 0, 0, &AfterHex21Toggle},
    {"HexInfFirecrackers", "Infinite Firecracker Darts", &g_hexToggle[22], &g_hexReady[22], 0, 0, &AfterHex22Toggle},
    {"HexInfSmallLead", "Infinite Small Lead Shots", &g_hexToggle[23], &g_hexReady[23], 0, 0, &AfterHex23Toggle},
    {"HexInfHeavyShots", "Infinite Heavy Shots Ammo", &g_hexToggle[24], &g_hexReady[24], 0, 0, &AfterHex24Toggle},
    {"HexInfMortars", "Infinite Mortars Ammo", &g_hexToggle[25], &g_hexReady[25], 0, 0, &AfterHex25Toggle},
    {"HexInfFireBarrels", "Infinite Fire Barrels", &g_hexToggle[26], &g_hexReady[26], 0, 0, &AfterHex26Toggle},
    {"HexInfHarpoons", "Infinite Harpoons", &g_hexToggle[27], &g_hexReady[27], 0, 0, &AfterHex27Toggle},
    {"HexInfSwivelAmmo", "Infinite Swivel Guns Ammo", &g_hexToggle[28], &g_hexReady[28], 0, 0, &AfterHex28Toggle},
    {"HexInfMetal", "Infinite Metal", &g_hexToggle[29], &g_hexReady[29], 0, 0, &AfterHex29Toggle},
    {"HexInfWood", "Infinite Wood", &g_hexToggle[30], &g_hexReady[30], 0, 0, &AfterHex30Toggle},
    {"HexInfSugar", "Infinite Sugar", &g_hexToggle[31], &g_hexReady[31], 0, 0, &AfterHex31Toggle},
    {"HexInfCloth", "Infinite Cloth", &g_hexToggle[32], &g_hexReady[32], 0, 0, &AfterHex32Toggle},
    {"HexInfRum", "Infinite Rum", &g_hexToggle[33], &g_hexReady[33], 0, 0, &AfterHex33Toggle},
    {"HexInfCrew", "Infinite Crew", &g_hexToggle[34], &g_hexReady[34], 0, 0, &AfterHex34Toggle},
    {"HexShipInvisibility", "Ship Invisibility", &g_hexToggle[35], &g_hexReady[35], 0, 0, &AfterHex35Toggle},
    {"HexLowEnemyShips", "Low Enemy Ships Health", &g_hexToggle[36], &g_hexReady[36], 0, 0, &AfterHex36Toggle},
    {"HexInfAllyShips", "Infinite Ally Ships Health", &g_hexToggle[37], &g_hexReady[37], 0, 0, &AfterHex37Toggle},
    {"HexFastShipGuns", "Fast Ship Guns Reload", &g_hexToggle[38], &g_hexReady[38], 0, 0, &AfterHex38Toggle},
    {"HexInfRowboat", "Infinite Rowboat Health", &g_hexToggle[39], &g_hexReady[39], 0, 0, &AfterHex39Toggle},
    {"HexNoShipNotoriety", "No Ship Notoriety", &g_hexToggle[40], &g_hexReady[40], 0, 0, &AfterHex40Toggle},
    {"HexMaxShipNotoriety", "Maximum Ship Notoriety", &g_hexToggle[41], &g_hexReady[41], 0, 0, &AfterHex41Toggle},
    {"HexInfShipResourcesSale", "Infinite Ship Resources Sale", &g_hexToggle[42], &g_hexReady[42], 0, 0, &AfterHex42Toggle},
    {"HexInfHuntingGoodsSale", "Infinite Hunting Goods Sale", &g_hexToggle[43], &g_hexReady[43], 0, 0, &AfterHex43Toggle},
    {"HexLowEnemies", "Low Enemies Health", &g_hexToggle[44], &g_hexReady[44], 0, 0, &AfterHex44Toggle},
    {"HexInfAllies", "Infinite Allies Health (hex)", &g_hexToggle[45], &g_hexReady[45], 0, 0, &AfterHex45Toggle},
    {"HexLowAnimals", "Low Animals Health", &g_hexToggle[46], &g_hexReady[46], 0, 0, &AfterHex46Toggle},
    {"HexSetTimeOfDay", "Set Time Of Day", nullptr, &g_hexReady[47], 0, 0, &AfterHex47Toggle},
    {"HexStopTimeOfDay", "Stop Current Time Of Day", &g_hexToggle[48], &g_hexReady[48], 0, 0, &AfterHex48Toggle},
    {"HexTimePlusHour", "Increase Time Of Day (+1 hour)", nullptr, &g_hexReady[49], 0, 0, &AfterHex49Toggle},
    {"HexTimeMinusHour", "Decrease Time Of Day (-1 hour)", nullptr, &g_hexReady[50], 0, 0, &AfterHex50Toggle},
    {"HexFullSync", "Full Memory Synchronization", &g_hexToggle[51], &g_hexReady[51], 0, 0, &AfterHex51Toggle},
    {"HexFreeCraft", "Free Items Craft", &g_hexToggle[52], &g_hexReady[52], 0, 0, &AfterHex52Toggle},
    {"HexUnlockCheats", "Unlock In-Game Cheats", &g_hexToggle[53], &g_hexReady[53], 0, 0, &AfterHex53Toggle},
    {"HexInfFleetResources", "Infinite Kenway's Fleet Resources", &g_hexToggle[54], &g_hexReady[54], 0, 0, &AfterHex54Toggle},
    {"HexFastNaval", "Fast Naval Missions Completion", &g_hexToggle[55], &g_hexReady[55], 0, 0, &AfterHex55Toggle},
    {"HexHighOdds", "High Naval Missions Success Odds", &g_hexToggle[56], &g_hexReady[56], 0, 0, &AfterHex56Toggle},
    {"HexInfNavalShipHealth", "Infinite Naval Missions Ships Health", &g_hexToggle[57], &g_hexReady[57], 0, 0, &AfterHex57Toggle},
    {"HexNoTradeReq", "No Naval Missions Trade Requirement", &g_hexToggle[58], &g_hexReady[58], 0, 0, &AfterHex58Toggle},
    {"HexDesync", "Get Desynchronization (hex)", nullptr, &g_hexReady[59], 0, 0, &AfterHex59Toggle},
};

constexpr int kActionCount = sizeof(g_actions) / sizeof(g_actions[0]);
// The last block of actions follows HexFeature order, including redirected rows.
constexpr int kFirstHexAction = kActionCount - kHexFeatureCount;

bool ActionAvailable(int index) {
    const ToggleAction& action = g_actions[index];
    const int feature = index - kFirstHexAction;
    return action.ready && *action.ready && !HexNativeControl(feature) && !HexBlockedBy(feature);
}

struct FreeCamControlBinding {
    const char* id;
    const char* label;
    int key;
    int gamepadButton;
    int defaultKey;
    int defaultGamepadButton;
};

FreeCamControlBinding g_freeCamControls[] = {
    {"MoveForward", "Move Forward", VK_NUMPAD8, kGamepadButtonDpadUp, VK_NUMPAD8, kGamepadButtonDpadUp},
    {"MoveBackward", "Move Backward", VK_NUMPAD2, kGamepadButtonDpadDown, VK_NUMPAD2, kGamepadButtonDpadDown},
    {"StrafeLeft", "Strafe Left", VK_NUMPAD4, kGamepadButtonDpadLeft, VK_NUMPAD4, kGamepadButtonDpadLeft},
    {"StrafeRight", "Strafe Right", VK_NUMPAD6, kGamepadButtonDpadRight, VK_NUMPAD6, kGamepadButtonDpadRight},
    {"MoveUp", "Move Up", VK_NUMPAD7, kGamepadButtonLeftShoulder, VK_NUMPAD7, kGamepadButtonLeftShoulder},
    {"MoveDown", "Move Down", VK_NUMPAD9, kGamepadButtonRightShoulder, VK_NUMPAD9, kGamepadButtonRightShoulder},
    {"Boost", "Boost", VK_SHIFT, kGamepadButtonLeftTrigger, VK_SHIFT, kGamepadButtonLeftTrigger},
    {"Exit", "Exit Free Cam", VK_F10, kGamepadButtonB, VK_F10, kGamepadButtonB},
};

constexpr int kFreeCamControlCount = sizeof(g_freeCamControls) / sizeof(g_freeCamControls[0]);
constexpr int kFreeCamMoveForward = 0;
constexpr int kFreeCamMoveBackward = 1;
constexpr int kFreeCamStrafeLeft = 2;
constexpr int kFreeCamStrafeRight = 3;
constexpr int kFreeCamMoveUp = 4;
constexpr int kFreeCamMoveDown = 5;
constexpr int kFreeCamBoost = 6;
constexpr int kFreeCamExit = 7;

struct InventoryRefillEntry {
    const char* name;
    std::uintptr_t offset;
    int value;
};

InventoryRefillEntry g_inventoryRefillEntries[] = {
    {"Money", 0x00, 999999},
    {"Ship Crew", 0x80, 40},
    {"Mortar Shot Ammo", 0x84, 15},
    {"Heavy Shot Ammo", 0x88, 25},
    {"Fire Barrels", 0x8C, 25},
    {"Sugar", 0x9C, 2500},
    {"Rum", 0x98, 2500},
    {"Wood", 0xA0, 2500},
    {"Cloth", 0x90, 2500},
    {"Metal", 0x94, 2500},
    {"Bullets", 0x40, 30},
    {"Smoke Bombs", 0x04, 15},
    {"Sleep Darts", 0x78, 15},
    {"Berserk Darts", 0x7C, 15},
    {"Rope Darts", 0x54, 15},
    {"Firecrackers", 0xBC, 15},
    {"Blunderbuss", 0xDC, 15},
    {"Throwing Knives", 0xAC, 1},
    {"Harpoons", 0xA4, 40},
};

constexpr int kInventoryRefillEntryCount = sizeof(g_inventoryRefillEntries) / sizeof(g_inventoryRefillEntries[0]);
