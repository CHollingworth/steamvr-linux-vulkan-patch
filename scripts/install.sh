#!/usr/bin/env bash
source "$(dirname -- "$0")/common.sh"
make -C "$root"
VK_ICD_FILENAMES="$icd" make -C "$root" check
if [[ ${1:-} != --integrate ]]; then
    echo 'Build and smoke test complete. Run scripts/launch.sh. Optional --integrate modifies the SteamVR launcher.'
    exit 0
fi
python3 - "$launcher" "$root" "$icd" <<'PY'
import pathlib,sys,shlex,shutil
p=pathlib.Path(sys.argv[1]); backup=p.with_name(p.name+'.roomfix-original'); stamp=p.with_name(p.name+'.roomfix-installed')
s=p.read_text()
if backup.exists() or stamp.exists() or 'VK_LAYER_LOCAL_roomfix' in s:
    raise SystemExit('Existing modification detected; restore your original launcher first.')
lines=s.splitlines(keepends=True)
if not lines or not lines[0].startswith('#!'): raise SystemExit('Unknown launcher format')
lines.insert(1,'\nexport NODEVICE_SELECT=1\nexport VK_ICD_FILENAMES='+shlex.quote(sys.argv[3])+'\nexport VK_LAYER_PATH='+shlex.quote(sys.argv[2])+'\nexport VK_INSTANCE_LAYERS=VK_LAYER_LOCAL_roomfix\n')
shutil.copy2(p,backup)
p.write_text(''.join(lines)); shutil.copy2(p,stamp)
print('Launcher modified. Launch via SteamVR menu. Experimental integration.')
PY
