# korz-conn

Connection manager for the korz dongle. Build 1: **hunting**.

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

## Later builds

Device slots, the connections screen (full screen, like the calculator) and per-device rules.
