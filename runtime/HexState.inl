// Private unity fragment; included by AC4Tools.cpp inside its namespace.
// Hex +64 trainer features ported into AC4Tools (see patches/HexFeatures.inl).
// Toggle/ready arrays are indexed by HexFeature; metadata drives the Hex
// overlay tab, g_actions hotkeys and ini keys.
enum HexFeature {
    kHexInvulnerability, kHexInvisibility, kHexFastLoot, kHexFastSteal,
    kHexInfSleepDartDuration, kHexInfBerserkDuration, kHexFastBerserk,
    kHexInfiniteBreath, kHexNoReload, kHexFastMovement, kHexFreezeEveryone,
    kHexHighJump, kHexTeleport, kHexNoclip, kHexStopCountdown,
    kHexInfMoney, kHexInfBullets, kHexInfKnives, kHexInfSmoke, kHexInfRopeDarts,
    kHexInfSleepDarts, kHexInfBerserkDarts, kHexInfFirecrackers, kHexInfSmallLead,
    kHexInfHeavyShots, kHexInfMortars, kHexInfFireBarrels, kHexInfHarpoons,
    kHexInfSwivelAmmo,
    kHexInfMetal, kHexInfWood, kHexInfSugar, kHexInfCloth, kHexInfRum, kHexInfCrew,
    kHexShipInvisibility, kHexLowEnemyShips, kHexInfAllyShips, kHexFastShipGuns,
    kHexInfRowboat, kHexNoNotoriety, kHexMaxNotoriety, kHexInfShipSale,
    kHexInfHuntingSale,
    kHexLowEnemies, kHexInfAllies, kHexLowAnimals,
    kHexTimeSet, kHexTimeStop, kHexTimePlus, kHexTimeMinus, kHexFullSync,
    kHexFreeCraft, kHexUnlockCheats,
    kHexInfFleetResources, kHexFastNaval, kHexHighOdds, kHexInfNavalShipHealth,
    kHexNoTradeReq, kHexDesync,
    kHexFeatureCount
};
struct HexFeatureInfo {
    const char* id;
    const char* label;
    const char* group;
    bool oneShot;
};
constexpr HexFeatureInfo kHexFeatures[kHexFeatureCount] = {
    {"HexInvulnerability", "Invulnerability", "Player", false},
    {"HexInvisibility", "Invisibility", "Player", false},
    {"HexFastBodiesLoot", "Fast Bodies Loot", "Player", false},
    {"HexFastSteal", "Fast Steal", "Player", false},
    {"HexInfSleepDartDuration", "Infinite Sleep Dart Duration", "Player", false},
    {"HexInfBerserkDuration", "Infinite Berserk Dart Duration", "Player", false},
    {"HexFastBerserk", "Fast Berserk Dart Effect", "Player", false},
    {"HexInfiniteBreath", "Infinite Breath", "Player", false},
    {"HexNoReload", "No Reload", "Player", false},
    {"HexFastMovement", "Fast Movement Speed", "Player", false},
    {"HexFreezeEveryone", "Freeze Everyone In Place", "Player", false},
    {"HexHighJump", "High Jump", "Player", false},
    {"HexTeleportToMarker", "Teleport To Custom Marker", "Player", true},
    {"HexNoclip", "No Clip", "Player", false},
    {"HexStopCountdown", "Stop Countdown Timer", "Player", false},
    {"HexInfMoney", "Infinite Money", "Items", false},
    {"HexInfBullets", "Infinite Bullets", "Items", false},
    {"HexInfThrowingKnives", "Infinite Throwing Knives", "Items", false},
    {"HexInfSmokeBombs", "Infinite Smoke Bombs", "Items", false},
    {"HexInfRopeDarts", "Infinite Rope Darts", "Items", false},
    {"HexInfSleepDarts", "Infinite Sleep Darts", "Items", false},
    {"HexInfBerserkDarts", "Infinite Berserk Darts", "Items", false},
    {"HexInfFirecrackers", "Infinite Firecracker Darts", "Items", false},
    {"HexInfSmallLead", "Infinite Small Lead Shots", "Items", false},
    {"HexInfHeavyShots", "Infinite Heavy Shots Ammo", "Items", false},
    {"HexInfMortars", "Infinite Mortars Ammo", "Items", false},
    {"HexInfFireBarrels", "Infinite Fire Barrels", "Items", false},
    {"HexInfHarpoons", "Infinite Harpoons", "Items", false},
    {"HexInfSwivelAmmo", "Infinite Swivel Guns Ammo", "Items", false},
    {"HexInfMetal", "Infinite Metal", "Resources", false},
    {"HexInfWood", "Infinite Wood", "Resources", false},
    {"HexInfSugar", "Infinite Sugar", "Resources", false},
    {"HexInfCloth", "Infinite Cloth", "Resources", false},
    {"HexInfRum", "Infinite Rum", "Resources", false},
    {"HexInfCrew", "Infinite Crew", "Resources", false},
    {"HexShipInvisibility", "Ship Invisibility", "Ship", false},
    {"HexLowEnemyShips", "Low Enemy Ships Health", "Ship", false},
    {"HexInfAllyShips", "Infinite Ally Ships Health", "Ship", false},
    {"HexFastShipGuns", "Fast Ship Guns Reload", "Ship", false},
    {"HexInfRowboat", "Infinite Rowboat Health", "Ship", false},
    {"HexNoShipNotoriety", "No Ship Notoriety", "Ship", false},
    {"HexMaxShipNotoriety", "Maximum Ship Notoriety", "Ship", false},
    {"HexInfShipResourcesSale", "Infinite Ship Resources Sale", "Ship", false},
    {"HexInfHuntingGoodsSale", "Infinite Hunting Goods Sale", "Ship", false},
    {"HexLowEnemies", "Low Enemies Health", "NPCs", false},
    {"HexInfAllies", "Infinite Allies Health", "NPCs", false},
    {"HexLowAnimals", "Low Animals Health", "NPCs", false},
    {"HexSetTimeOfDay", "Set Time Of Day", "World", true},
    {"HexStopTimeOfDay", "Stop Current Time Of Day", "World", false},
    {"HexTimePlusHour", "Increase Time Of Day (+1 hour)", "World", true},
    {"HexTimeMinusHour", "Decrease Time Of Day (-1 hour)", "World", true},
    {"HexFullSync", "Full Memory Synchronization", "World", false},
    {"HexFreeCraft", "Free Items Craft", "World", false},
    {"HexUnlockCheats", "Unlock In-Game Cheats", "World", false},
    {"HexInfFleetResources", "Infinite Kenway's Fleet Resources", "Kenway Fleet", false},
    {"HexFastNaval", "Fast Naval Missions Completion", "Kenway Fleet", false},
    {"HexHighOdds", "High Naval Missions Success Odds", "Kenway Fleet", false},
    {"HexInfNavalShipHealth", "Infinite Naval Missions Ships Health", "Kenway Fleet", false},
    {"HexNoTradeReq", "No Naval Missions Trade Requirement", "Kenway Fleet", false},
    {"HexDesync", "Desynchronize", "Player", true},
};
constexpr const char* HexNativeControl(int feature) {
    switch (feature) {
        case kHexInvulnerability: return "Player > God Mode";
        case kHexInvisibility: return "Player > Stealth Mode";
        case kHexInfiniteBreath: return "Player > Infinite Breath";
        case kHexNoReload: return "Player > No Reload";
        case kHexNoclip: return "Noclip > Enable Noclip";
        case kHexStopCountdown: return "Game > Freeze Mission Timer";
        case kHexInfAllies:
        case kHexInfAllyShips: return "Ship > Ally Godmode";
        case kHexDesync: return "Player > Desynchronize yourself";
        default: return nullptr;
    }
}

constexpr const char* HexBlockedBy(int feature, bool lockItems = g_lockConsumables,
                                   bool noCooldown = g_noCannonCooldown) {
    if (feature >= kHexInfBullets && feature <= kHexInfHarpoons && lockItems)
        return "Player > Lock Consumables (incl Ship Ammo)";
    if (feature == kHexFastShipGuns && noCooldown)
        return "Ship > No Cannon Cooldown";
    return nullptr;
}

bool g_hexToggle[kHexFeatureCount]{};
bool g_hexReady[kHexFeatureCount]{};
// Adjustable values (hex defaults).
std::atomic<int> g_hexMoneyValue{100000};
std::atomic<int> g_hexResourceValues[6]{{2500}, {2500}, {2500}, {2500}, {2500}, {40}};
constexpr bool HexValidAmount(int value) { return value >= 0; }
float g_hexMoveSpeed = 1.75f;
float g_hexJumpHeight = 7.25f;
float g_hexTimeOfDay = 12.0f;
float g_hexTeleportHeight = 120.25f;
