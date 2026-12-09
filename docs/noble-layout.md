<!-- SPDX-License-Identifier: MIT -->
# The noble layout (nobleirish's fork)

This fork keeps MEVR's hands, body, holsters, two-handed guns, scopes, melee and stereo, and puts the buttons where the
earlier ME2 VR add-on (v31) had them. It is on by default; `[Controls] layout = mevr` in the game's `MEVR.ini` brings back
MEVR's own buttons.

| Button (on foot) | Noble layout | MEVR's own |
|---|---|---|
| X | Power wheel at the left palm. **Time slows** while it's open; let go of X on a power and it is **cast at once** at what your left hand, gun or eyes point at | Power wheel: let go to equip, push the left hand to cast |
| Y | Reload | Squad arc |
| B (hold) | The game's weapon wheel at your hand: the right stick picks, let go of B to take it; Y closes it unchanged | Reload |
| Left trigger (hold) | Send the squad: an arc from your left hand, let go where it lands; double-tap to call them back | Weapon wheel |
| Left grip | Hold the gun with both hands, grenade at the chest (unchanged) | same |
| Right grip | Draw from a holster and hold the gun (unchanged) | same |
| A | Use; hold to sprint; double-tap to vault (unchanged) | same |

Menus, conversations, vehicles and the VR menu keep MEVR's buttons. While a Biotics or Tech tile makes the left trigger
the focus, or First Aid's chest press is ready, the left trigger stays the trigger.

Settings (`[Controls]` in `MEVR.ini`, next to the game's exe for ME2/ME3, `ASI\LE1MEVR.ini` for ME1):

```ini
[Controls]
layout = noble     ; noble or mevr
slowTime = 0.15    ; the world's speed while the power wheel is open; 1 keeps it running
castOnPick = 1     ; 0: the pick only equips, and a push of the left hand casts
```

The code: `core/vr/ButtonLayout` (the host moves the physical buttons, HostServices v53), `game/ButtonLayout` (which
moves are allowed each tick), `game/PowerWheel` (slowed time, cast on the pick). Logs `button layout:`.
