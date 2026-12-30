#!/bin/sh
# DEV: last step of the shutdown: reboot with a mode if lynx-reboot asked for one
[ -s /run/lynx-reboot ] || exit 0
sync
exec /lynx/rebootto "$(cat /run/lynx-reboot)"
