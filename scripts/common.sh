#!/usr/bin/env bash
set -euo pipefail
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)
vr=${STEAMVR_DIR:-$HOME/.local/share/Steam/steamapps/common/SteamVR}
if [[ ! -d "$vr" && -z ${STEAMVR_DIR:-} ]]; then
    vr=$HOME/.steam/steam/steamapps/common/SteamVR
fi
room=$vr/tools/steamvr_room_setup/linux64
launcher=$room/steamvr_room_setup.sh
icd=${ROOMFIX_ICD:-/usr/share/vulkan/icd.d/nvidia_icd.json}
[[ -x "$room/steamvr_room_setup" && -f "$icd" ]] || { echo 'Set STEAMVR_DIR and ROOMFIX_ICD to valid paths.' >&2; exit 1; }
