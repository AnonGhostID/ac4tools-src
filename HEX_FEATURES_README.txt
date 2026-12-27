AC4Tools + hex features (UNTESTED in-game — static verification only)
=====================================================================
Install: copy dinput8.dll and the scripts folder into the AC4 Black Flag
game folder (next to AC4BFSP.exe). Menu key: B. New "Hex" tab contains
60 ported hex +64 trainer features, all hotkey-bindable in the Hotkeys
tab / AC4Tools.ini.

Changes vs stock AC4Tools v1.08:
- SHA256 build gate relaxed to exe name + image base 0x400000; every
  feature byte-checks its own site and refuses individually on mismatch.
  This lets it run on non-Steam builds whose code bytes match.
- TimeScale accepts both known byte variants at its site.
- Ship godmode hook replaced by hex Ships handler (player/enemy/ally
  ship health + ship invisibility). Lock Consumables site now handled
  by hex Items handler (per-type infinite items + infinite money).
- Added: hex invulnerability/invisibility, fast loot/steal, dart
  durations, fast berserk, hex breath/no-reload sites, fast movement,
  freeze everyone, high jump, teleport to marker, hex noclip
  (WASD/Space/LCtrl), countdown timer site, infinite money + 12 item
  types + swivel ammo, infinite metal/wood/sugar/cloth/rum/crew,
  ship invisibility, low enemy ships, infinite ally ships, fast ship
  guns, infinite rowboat, no/max ship notoriety, infinite ship
  resources/hunting goods sale, low enemies, infinite allies (hex),
  low animals, set/stop/+1h/-1h time of day, full memory sync, free
  craft, unlock in-game cheats, infinite Kenway fleet resources,
  fast naval missions, infinite naval ship health, no trade
  requirement, hex desync.
- High Naval Missions Success Odds: AOB pattern is for the other game
  build and does not match this exe; feature shows unavailable and
  will only activate if the pattern is present.
- Already-existing AC4Tools features kept as-is: player/ship/ally
  godmode, stealth, breath, no reload, no fall damage, eagle vision
  sprint, kill civilians, show collectibles, freeze mission timer,
  noclip, time scale, free cam, unlocks, hood/crouch, refills.

WARNING: not tested in-game. Back up your save (save3dmgames) first.
Enable file logging in scripts/AC4Tools.ini ([Logging] EnableFile=1)
to see per-feature install/refusal reasons. Do not run the hex trainer
at the same time — overlapping hooks will conflict.
