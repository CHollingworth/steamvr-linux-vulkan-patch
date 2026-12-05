#!/usr/bin/env bash
set -euo pipefail
root=$(cd -- "$(dirname -- "$0")/.." && pwd -P)
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
export STEAMVR_DIR="$tmp/Steam VR"
export ROOMFIX_ICD="$tmp/icd.json"
room="$STEAMVR_DIR/tools/steamvr_room_setup/linux64"
mkdir -p "$room" "$tmp/bin"
printf '{}\n' > "$ROOMFIX_ICD"
printf '#!/bin/sh\nexit 0\n' > "$room/steamvr_room_setup"
printf '#!/bin/sh\n# original\nexit 0\n' > "$room/steamvr_room_setup.sh"
chmod +x "$room/steamvr_room_setup" "$room/steamvr_room_setup.sh"
cp "$room/steamvr_room_setup.sh" "$tmp/original"
printf '#!/bin/sh\nexit "${MOCK_MAKE_STATUS:-0}"\n' > "$tmp/bin/make"
chmod +x "$tmp/bin/make"
export PATH="$tmp/bin:$PATH"
launcher="$room/steamvr_room_setup.sh"
MOCK_MAKE_STATUS=1 "$root/scripts/install.sh" --integrate && exit 1
cmp "$launcher" "$tmp/original"
"$root/scripts/install.sh"
cmp "$launcher" "$tmp/original"
"$root/scripts/install.sh" --integrate
bash -n "$launcher"
grep -q VK_LAYER_LOCAL_roomfix "$launcher"
"$root/scripts/install.sh" --integrate && exit 1
cp "$launcher" "$tmp/integrated"
printf '# external edit\n' >> "$launcher"
"$root/scripts/uninstall.sh" && exit 1
grep -q 'external edit' "$launcher"
cp "$tmp/integrated" "$launcher"
"$root/scripts/uninstall.sh"
cmp "$launcher" "$tmp/original"
[[ ! -e "$launcher.roomfix-original" && ! -e "$launcher.roomfix-installed" ]]
"$root/scripts/uninstall.sh"
echo 'Launcher regression tests passed.'
