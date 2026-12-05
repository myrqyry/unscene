#!/usr/bin/env bash
# All platform infrastructure is in the immutable shared CI engine.
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
[[ "${TARGET:?}" =~ ^(linux-x86_64|windows-x64|macos-arm64|macos-x86_64)$ && "${OBS_VERSION:?}" =~ ^(32\.2\.0|33\.0\.3)$ && "${MODULE:?}" == unscene && "${PUBLIC_NAME:?}" == unscene ]]
engine="${OBS_CI_ENGINE_ROOT:?Pinned shared engine required}"
if [[ "$TARGET" == linux-x86_64 ]]; then
 # Preserve the old explicit local override without permitting hosted use.
 if [[ -n "${UNSCENE_OBS_SDK:-}" ]]; then
  [[ -z "${OBS_CI_LOCAL_SDK:-}" || "$OBS_CI_LOCAL_SDK" == "$UNSCENE_OBS_SDK" ]]
  export OBS_CI_LOCAL_SDK="$UNSCENE_OBS_SDK"
 fi
 exec python "$engine/scripts/standard_linux.py" "$root"
fi
exec python "$engine/scripts/native_caller.py" "$root"
