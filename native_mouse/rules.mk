# QMK Native Mouse module -- compile-time dependencies.

# Raw HID transport: the module owns raw_hid_receive (or hooks via
# via_command_kb when VIA_ENABLE is set), so the raw HID interface
# must be in the build.
RAW_ENABLE := yes

# The module owns the entire mouse-keypos ABI (MOUSE_BUTTON_COUNT,
# KEYLOC_MOUSE_*, MAKE_MOUSE_*_EVENT, mouse_buttonmap, ...). Define
# MOUSE_MAP_ENABLE so user keymaps can `#ifdef MOUSE_MAP_ENABLE` around
# their mouse_buttonmap / mouse_wheelmap declarations and stay portable
# across firmwares that don't enable this module. Trailing `=` matches
# the bare `#define` form used in keyboard config.h files so a keyboard
# that already opted in doesn't trip -Werror=macro-redefined.
OPT_DEFS += -DMOUSE_MAP_ENABLE=

# Strong overrides of core dispatch functions (keymap_key_to_keycode
# and the source-layer cache wrappers) live in a dedicated TU so the
# standalone test harness in tests/ can compile native_mouse.c without
# stubs for the wider action-pipeline surface. Core's auto SRC rule
# only picks up the eponymous <module>.c, so add this one explicitly.
SRC += $(MODULE_PATH_NATIVE_MOUSE)/keymap_overrides.c

# FRAME wire format carries int16 LE motion deltas. mouse_xy_report_t
# is int8 unless MOUSE_EXTENDED_REPORT is defined, so without this a
# fast cursor flick truncates (dx=200 wraps to -56 and the host sees
# teleport rather than the spec-promised clip). Trailing `=` matches
# the bare `#define MOUSE_EXTENDED_REPORT` form used in keyboard
# config.h files, so a keyboard that already opted in doesn't trip
# -Werror=macro-redefined.
OPT_DEFS += -DMOUSE_EXTENDED_REPORT=
