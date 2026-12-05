# Chests (En_Box)

USA `code.bin`. Read from the disassembly (`EnBox_Init` 0x1899EC, `EnBox_WaitOpen` 0x3F0EF0,
`EnBox_Open` 0x3EBF3C) and live in the z3d-mods harness (Kokiri Forest, the Kokiri Sword chest,
runs `chest-obs8`, `chest-obs9`).

## Fields
`EnBox` (0x398 bytes, `src/game/actors/En_Box/z_en_box.hpp`):
- `actionFunc` (+0x24C): `EnBox_WaitOpen` until opened, then `EnBox_Open`; a chest whose
  treasure flag is already set goes straight to `EnBox_Open` with `openStep` 0.
- `openStep` (+0x38C, s16), N64's `unk_1F4`: the player's opening code sets it to 1 for the slow
  opening (a new item: Link's long animation, the light `Demo_Tre_Lgt` and the fanfare
  0x1000599) or -1 for the kick (an item already owned). `EnBox_Open` holds it there while the
  lid's animation plays, then counts it one a tick to +-120 (`EN_BOX_OPEN_STEPS`).
- `type` (+0x391): `params >> 12`, as N64's `ENBOX_TYPE_*`.

## The opening, tick by tick (slow, Kokiri Sword)
- The tick A is pressed: the player's `stateFlags1` gets 0x20000C00 (N64's
  `PLAYER_STATE1_10 | 11 | 29`; 0x400 is `PLAYER_STATE1_GETTING_ITEM`) and the chest's
  `openStep` becomes 1.
- About 100 ticks later the lid's animation ends and `openStep` starts counting.
- About 246 ticks after A the item's text opens (`gMessageManager.boxMode` 0x5C27B0 goes
  0 -> 2 -> 5); `openStep` reaches 120 a few ticks later.
- Closing the text clears `stateFlags1` to 0: Link is free.
- `Player.getItemId` (+0x12AC) keeps the item's id (0x27, `GI_SWORD_KOKIRI`) through the text;
  it is not cleared when the item is given.

The kick takes about 30 ticks from A to the text. Whether the opening is slow follows the
inventory: with the sword's bit set in `inventory.equipment` (bit 0 of +0x8C+0x2A, a u16) the
same chest kicks.
