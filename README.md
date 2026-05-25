# qmk_modules

Community modules for [QMK Firmware](https://github.com/qmk/qmk_firmware),
authored by [@schuay](https://github.com/schuay).

## Modules

| Path | What it does |
|---|---|
| [`modules/schuay/mouse_bridge/`](modules/schuay/mouse_bridge/) | Routes host-side mouse events through the QMK action pipeline via the daemon below. Companion to the `MOUSE_MAP_ENABLE` core feature. Killer scenario: shift-click on a held home-row mod with no `TAPPING_TERM` wait. |

## Daemon

[`daemon/`](daemon/) -- Linux host-side daemon that grabs evdev mouse
devices and forwards their events over Raw HID to any QMK keyboard
with a compatible module installed. Currently the only consumer is
the `mouse_bridge` module; the daemon would serve future
mouse-routing modules too.

## Using a module

In your keymap's `keymap.json`:

```json
{
    "modules": ["schuay/mouse_bridge"]
}
```

QMK's build system finds modules under `~/qmk_userspace/modules/` or
`~/qmk_firmware/modules/`. The easiest path is to clone this repo
beside your userspace and symlink:

```sh
ln -s ~/path/to/qmk_modules/modules/schuay ~/qmk_userspace/modules/schuay
```

See each module's README for the rest of its setup.
