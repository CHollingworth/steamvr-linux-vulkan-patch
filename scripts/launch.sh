#!/usr/bin/env bash
source "$(dirname -- "$0")/common.sh"
[[ -f "$root/libroomfix.so" ]] || { echo 'Run make first.' >&2; exit 1; }
cd "$room"
export NODEVICE_SELECT=1 VK_ICD_FILENAMES="$icd" VK_LAYER_PATH="$root" VK_INSTANCE_LAYERS=VK_LAYER_LOCAL_roomfix
exec ./steamvr_room_setup -force-vulkan -popupwindow "$@"
