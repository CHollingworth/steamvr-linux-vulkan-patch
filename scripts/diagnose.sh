#!/usr/bin/env bash
source "$(dirname -- "$0")/common.sh"
uname -sr
command -v nvidia-smi >/dev/null && nvidia-smi --query-gpu=name,driver_version --format=csv || true
command -v vulkaninfo >/dev/null && VK_ICD_FILENAMES="$icd" vulkaninfo --summary || true
log="$HOME/.local/share/Steam/logs/vrclient_steamvr_room_setup.txt"
if [[ -f "$log" ]]; then grep -E 'Failed to fetch KHR|Failed to load extension|App key after connect|No controllers detected' "$log" | tail -30 || true; fi
