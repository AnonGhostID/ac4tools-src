AC4Tools + hex features (UNTESTED in-game — static verification only)
=====================================================================
Install: copy dinput8.dll and the scripts folder into the AC4 Black Flag
game folder (next to AC4BFSP.exe). Menu key: B. New "Hex" tab contains
60 entries. Nine point to existing AC4Tools controls rather than installing
second copies. Set their hotkeys on the native actions; old Hex bindings
for these rows are ignored.

Hex tab status:
- Use: follow the displayed tab and control. Player > God Mode is called
  Player Godmode in Hotkeys. Ship > Ally Godmode covers allies and ships.
- Blocked: turn off Player > Lock Consumables to choose individual locks
  from Bullets through Harpoons, or Ship > No Cannon Cooldown to use Fast
  Ship Guns Reload. Native options turn off the corresponding Hex locks.
  They stay off until selected again. Money and swivel ammo are separate.
- Unavailable: the feature did not pass this build's compatibility checks.

Changes vs stock AC4Tools v1.08:
- SHA256 build gate relaxed to exe name + image base 0x400000; every
  feature byte-checks its own site and refuses individually on mismatch.
  This lets it run on non-Steam builds whose code bytes match.
- TimeScale accepts both known byte variants at its site.
- Ship godmode hook replaced by hex Ships handler (player/enemy/ally
  ship health + ship invisibility). Lock Consumables site now handled
  by hex Items handler (per-type infinite items + infinite money).
- Added: fast loot/steal, dart durations, fast berserk, fast movement,
  freeze everyone, high jump, teleport to marker, infinite money + 12 item
  types + swivel ammo, infinite metal/wood/sugar/cloth/rum/crew,
  ship invisibility, low enemy ships, fast ship
  guns, infinite rowboat, no/max ship notoriety, infinite ship
  resources/hunting goods sale, low enemies,
  low animals, set/stop/+1h/-1h time of day, full memory sync, free
  craft, unlock in-game cheats, infinite Kenway fleet resources,
  fast naval missions, infinite naval ship health, no trade requirement.
- High Naval Missions Success Odds remains visible but unsupported.
- Set a map marker before teleporting. The +/-1h buttons use the live
  game clock and wrap at midnight. Selecting a ship notoriety lock
  turns the opposite lock off. Negative inventory amounts are rejected.
- Fast Berserk and Infinite Berserk Duration are mutually exclusive.
  Infinite Duration suppresses expiration without changing individual
  deadlines. An overdue effect can expire as soon as you switch it off.
- Already-existing AC4Tools features kept as-is: player/ship/ally
  godmode, stealth, breath, no reload, no fall damage, eagle vision
  sprint, kill civilians, show collectibles, freeze mission timer,
  noclip, time scale, free cam, unlocks, hood/crouch, refills.

WARNING: not tested in-game. Back up your save (save3dmgames) first.
Enable file logging in scripts/AC4Tools.ini ([Logging] EnableFile=1)
to see per-feature install/refusal reasons. Do not run the hex trainer
at the same time — overlapping hooks will conflict.
