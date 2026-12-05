#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
module=$(realpath "${1:-build/unscene.so}")
media=$(realpath "${2:-../obs-streaming-media/build/obs-streaming-media.so}")
root=$(mktemp -d /tmp/unscene-media-health.XXXXXX)
echo "Evidence: $root"
cfg="$root/home/.config/obs-studio"
mkdir -p "$cfg/plugins/unscene/bin/64bit" "$cfg/plugins/media-health-probe/bin/64bit"
cp "$module" "$cfg/plugins/unscene/bin/64bit/unscene.so"
mkdir -p "$cfg/plugins/obs-streaming-media/bin/64bit"
cp "$media" "$cfg/plugins/obs-streaming-media/bin/64bit/obs-streaming-media.so"
# Self-contained two-scene fixture, no third-party canvas configuration.
python3 - "$cfg" <<'PYFIXTURE'
import json,sys,uuid
from pathlib import Path
p=Path(sys.argv[1])/'basic'/'scenes'
p.mkdir(parents=True,exist_ok=True)
names=['Program fixture','Inactive fixture']
sources=[dict(name=name,uuid=str(uuid.uuid4()),id='scene',versioned_id='scene',
              settings=dict(custom_size=False,items=[],id_counter=0),enabled=True,
              volume=1.0,balance=.5,mixers=0,canvas_uuid='6c69626f-6273-4c00-9d88-c5136d61696e')
         for name in names]
(p/'Untitled.json').write_text(json.dumps(dict(name='Untitled',sources=sources,
     scene_order=[dict(name=name) for name in names],current_scene=names[0],
     current_program_scene=names[0],canvases=[],groups=[],current_transition='Fade',
     transition_duration=300,version=2)))
PYFIXTURE
printf '[General]\nFirstRun=true\nConfirmOnExit=false\n[Appearance]\nTheme=com.myrqyry.Colorway.RosePine.Love\nFontScale=10\nDensity=-2\n' >"$cfg/user.ini"
g++ -std=c++17 -fPIC -shared tests/native/media-health-probe.cpp -o "$cfg/plugins/media-health-probe/bin/64bit/media-health-probe.so" $(pkg-config --cflags --libs Qt6Widgets Qt6Test) -I/usr/local/include/obs -I/usr/include/obs -lobs -lobs-frontend-api
# Optional mount namespace isolates a machine with distro-installed
# third-party plugins from the known OBS build, without changing the host.
launcher=()
if [[ -n "${OBS_TEST_SYSTEM_PLUGIN_DIR:-}" ]]; then
  launcher=(bwrap --bind / / --ro-bind "$OBS_TEST_SYSTEM_PLUGIN_DIR" "${OBS_TEST_SYSTEM_PLUGIN_TARGET:-/usr/lib/x86_64-linux-gnu/obs-plugins}" --)
fi
set +e
timeout 35s xvfb-run -a -s '-screen 0 1440x900x24' env HOME="$root/home" XDG_CONFIG_HOME="$cfg/.." XDG_CACHE_HOME="$root/home/.cache" XDG_DATA_HOME="$root/home/.local/share" SELECT_ROOT="$root" LIBGL_ALWAYS_SOFTWARE=1 LP_NUM_THREADS=2 "${launcher[@]}" obs --multi --disable-shutdown-check --no-updater >"$root/obs.log" 2>&1
rc=$?
set -e
grep -E 'MEDIACHECK' "$root/obs.log" || true
echo "OBS_EXIT=$rc"
[[ "$rc" == 0 ]]
[[ $(grep -c 'MEDIACHECK .*=[1]$' "$root/obs.log") == 6 ]]
! grep -q 'MEDIACHECK .*=[0]$' "$root/obs.log"
