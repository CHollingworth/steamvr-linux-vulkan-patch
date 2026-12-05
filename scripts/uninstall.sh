#!/usr/bin/env bash
source "$(dirname -- "$0")/common.sh"
backup=$launcher.roomfix-original
stamp=$launcher.roomfix-installed
if [[ ! -f "$backup" || ! -f "$stamp" ]]; then echo 'No managed integration found.'; exit 0; fi
if ! cmp -s "$launcher" "$stamp"; then echo 'Launcher changed since installation; refusing to overwrite. Inspect backup manually.' >&2; exit 1; fi
cp -p -- "$backup" "$launcher"
rm -- "$backup" "$stamp"
echo 'Original launcher restored. Delete project directory if desired.'
