# qmk_modules

Community modules for QMK Firmware. Authored by @schuay.

## Modules

| Module | Description |
|---|---|
| [`modules/schuay/mouse_bridge/`](modules/schuay/mouse_bridge/) | Routes host-side mouse events through the QMK action pipeline via a small daemon. Companion to the `MOUSE_MAP_ENABLE` core feature. |

## Daemon

| Path | Description |
|---|---|
| [`daemon/`](daemon/) | Linux host-side daemon that grabs evdev mouse devices and forwards events over Raw HID to any QMK keyboard with the `mouse_bridge` module installed. |

See the [`mouse_bridge` README](modules/schuay/mouse_bridge/README.md) for
the design walkthrough and getting-started instructions.
