# QMK Native Mouse module -- compile-time dependencies.

# Raw HID transport: the module owns raw_hid_receive (or hooks via
# via_command_kb when VIA_ENABLE is set), so the raw HID interface
# must be in the build.
RAW_ENABLE := yes

# FRAME wire format carries int16 LE motion deltas. mouse_xy_report_t
# is int8 unless MOUSE_EXTENDED_REPORT is defined, so without this a
# fast cursor flick truncates (dx=200 wraps to -56 and the host sees
# teleport rather than the spec-promised clip). Trailing `=` matches
# the bare `#define MOUSE_EXTENDED_REPORT` form used in keyboard
# config.h files, so a keyboard that already opted in doesn't trip
# -Werror=macro-redefined.
OPT_DEFS += -DMOUSE_EXTENDED_REPORT=
