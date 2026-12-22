# korz-conn

Connection manager for the korz dongle: **hunting** and the **connections screen**.

Select a Bluetooth profile with `&bt BT_SEL n` and the dongle hunts for what belongs to it,
for `CONN_HUNT_SECONDS` (default 60):

* **the computer** (the hunt ends when it connects): if profile n is bonded and its computer is not connected, the dongle advertises
  every 30 - 60 ms instead of ZMK's 100 - 150 ms. ZMK already advertises without stopping, so a
  shorter interval is all there is to gain; the computer still decides when to connect.
  A free profile (not bonded) does not hunt, it waits for pairing.
* **the device linked to the profile** (`CONN_PROFILE_n_DEVICE` in `config/conn_config.h`): the
  caliper module scans harder (`CAL_HUNT_*` in `caliper_config.h`), also when its search window is closed.

Press the same `&bt BT_SEL n` again to hunt again. `&bt BT_NXT` / `BT_PRV` do not hunt
(ZMK handles them inside its own file, outside the wrap).

## Switch on

In the dongle's `.conf`: `CONFIG_KORZ_CONN=y` (one line). Everything else is in `config/conn_config.h`
(copy `conn_config.h` from this module). Add the module to `west.yml`.
For logs: `CONFIG_KORZ_CONN_LOG_LEVEL_DBG=y` temporarily.

## Connections screen

`&conn CONN_TOGGLE` shows a full screen (drawn by korz-epaper, like the calculator). Add to the keymap:

    #include <behaviors/conn.dtsi>
    #include <dt-bindings/korz/conn.h>
    ... &conn CONN_TOGGLE ...

Commands: `CONN_TOGGLE`, `CONN_OPEN`, `CONN_CLOSE`, and for keys of your own `CONN_UP`, `CONN_DOWN`,
`CONN_ENTER`, `CONN_ESC` (the arrow, Enter and Esc keys do the same).

While it is on, the screen takes keys from the keyboard (arrows, Enter, Esc, Backspace, Delete, letters, digits,
space, `-`, `.`, Shift+`-` = `_`). It reads keycodes, so it works from any layer (qwerty, number, ...); no key reaches the computer
while the screen is open (a key still held from before is released normally). Mouse keys and the IMU mouse make no keycode and still work.

**Menu**: HOSTS, DEVICES, CLEAR ALL HOSTS, CLEAR ALL DEVICES (a question follows: Enter = yes, Esc = no).

**HOSTS** (the Bluetooth profiles): Enter selects the host (like `&bt BT_SEL n`, with its hunt), `F` forgets it, `E` renames it.
`*` marks the host in use. States: CONNECTED, BONDED, FREE.

**DEVICES** (the device slots of korz-caliper): Enter (or `S`) switches the slot on and searches, `R` rests,
`F` forgets, `O` on/off, `A` always on/off (look for the paired device all the time; `A` before the name marks it; saved), `E` renames. States: OFF, PAIRING (looking for a new device), LOOKING (for its paired device, inside the search window), ALWAYS (looking all the time),
HUNTING, SETUP, CONNECTED, RESTING, EMPTY.

**Names** (12 characters): `E`, type, Enter. Delete clears the line, Backspace erases one character, Esc cancels. Saved in the dongle;
a name equal to the default is stored as "no name". Defaults: `CONN_HOST_n_NAME` in `conn_config.h`, `CAL_SLOT_n_NAME` in `caliper_config.h`.

No idle timeout: close it with Esc in the menu or `&conn CONN_TOGGLE`.

## Later builds

Per-device rules.
