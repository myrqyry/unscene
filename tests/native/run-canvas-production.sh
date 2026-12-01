#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
module=$(realpath "${1:-build/unscene.so}")
root=$(mktemp -d /tmp/unscene-canvas-native.XXXXXX)
echo "Evidence: $root"
cfg="$root/home/.config/obs-studio"
mkdir -p "$cfg/plugins/unscene/bin/64bit" "$cfg/plugins/canvas-probe/bin/64bit" "$cfg/basic/scenes"
cp "$module" "$cfg/plugins/unscene/bin/64bit/unscene.so"
python3 - "$cfg" <<'PYFIXTURE'
import json,sys,uuid
from pathlib import Path
p=Path(sys.argv[1])/'basic'/'scenes'
name='Program fixture'
s=dict(name=name,uuid=str(uuid.uuid4()),id='scene',versioned_id='scene',settings=dict(custom_size=False,items=[],id_counter=0),enabled=True,volume=1.0,balance=.5,mixers=0,canvas_uuid='6c69626f-6273-4c00-9d88-c5136d61696e')
(p/'Untitled.json').write_text(json.dumps(dict(name='Untitled',sources=[s],scene_order=[dict(name=name)],current_scene=name,current_program_scene=name,canvases=[],groups=[],current_transition='Fade',transition_duration=300,version=2)))
PYFIXTURE
printf '[General]\nFirstRun=true\nConfirmOnExit=false\n' >"$cfg/user.ini"
g++ -std=c++17 -fPIC -shared tests/native/canvas-production-probe.cpp -o "$cfg/plugins/canvas-probe/bin/64bit/canvas-probe.so" $(pkg-config --cflags --libs Qt6Widgets Qt6Test) -I/usr/local/include/obs -I/usr/include/obs -lobs -lobs-frontend-api
launcher=()
if [[ -n "${OBS_TEST_SYSTEM_PLUGIN_DIR:-}" ]]; then
 launcher=(bwrap --bind / / --ro-bind "$OBS_TEST_SYSTEM_PLUGIN_DIR" "${OBS_TEST_SYSTEM_PLUGIN_TARGET:-/usr/lib/x86_64-linux-gnu/obs-plugins}" --)
fi
run() {
 local log=$1 count=$2; shift 2
 local rc=0
 timeout 35s xvfb-run -a -s '-screen 0 1440x900x24' env HOME="$root/home" XDG_CONFIG_HOME="$cfg/.." XDG_CACHE_HOME="$root/home/.cache" XDG_DATA_HOME="$root/home/.local/share" CANVAS_ROOT="$root" LIBGL_ALWAYS_SOFTWARE=1 LP_NUM_THREADS=2 "$@" "${launcher[@]}" obs --multi --disable-shutdown-check --no-updater >"$root/$log" 2>&1 || rc=$?
 grep 'CANVASCHECK' "$root/$log" || true
 echo "OBS_EXIT=$rc"
 [[ $rc == 0 ]]
 [[ $(grep -c 'CANVASCHECK .*=[1]$' "$root/$log") == "$count" ]]
 ! grep -q 'CANVASCHECK .*=[0]$' "$root/$log"
}
run first.log 11
run reopen.log 6 CANVAS_REOPEN=1
