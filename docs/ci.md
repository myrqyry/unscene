# Native CI and packaging

The [CI workflow](../.github/workflows/ci.yml) pins the shared workflow and uses
its full matrix with the [repository's caller verifier](../.github/scripts/ci-verify.sh).
The Rust replacement remains experimental. There is no release job.

| Target | OBS 32.2.0 | OBS 33.0.3 |
| --- | --- | --- |
| Linux x86_64 | Ubuntu 24.04; original flat legacy archive | Ubuntu 26.04; module at unscene/ root |
| Windows x64 | VS 2026; unscene/bin/64bit/unscene.dll | VS 2026; unscene/unscene.dll |
| macOS ARM64 | Native .plugin bundle | Native .plugin bundle |
| macOS x86_64 | Native .plugin bundle | Native .plugin bundle |

The immutable shared engine owns Linux and native SDK provisioning, Windows/macOS
renderer discovery, Qt test environments and CTest evidence. The small
[Unscene native requirements hook](../.github/scripts/ci-native.py) declares
real graphics tests, CMake options and exact license notices. Linux retains
its existing flat OBS32 archive and source package contract; the shared Rust
engine independently checks the source payload against that binary archive.
Linux requires 23 CTests; Windows/macOS require 22 (the snapshot GPU probe
is Linux-only). No required test may be skipped or silently disabled.

The layout table describes the preview packaging recipes. Extract a legacy
Linux32 archive into the Unscene plugin directory in the [README](../README.md#build-and-install).
Windows and Linux33 recipes use an enclosing `unscene` folder. The macOS
`unscene.plugin` bundle is ad-hoc signed, not notarized. Check `SHA256SUMS`
before extracting an artifact. A package does not establish native runtime support.

**License payload:** Linux, Windows and macOS packaging verifiers now require
byte-identical `LICENSE`, `MINGCUTE-LICENSE.txt` and `MINGCUTE-NOTICE.md`
alongside the native module (in bundle resources on macOS). Linux archives
and the legacy source payload checksum include all three documents.
Windows stage contract regression checks both SDK layouts and altered notices;
fresh hosted build/package results remain pending.

## Evidence

Hosted run 45905573913 built OBS32 and Unscene, ran 17/18 tests, then failed
filter-restore-test because obs_startup could not open an X display.
Reproduced locally with DISPLAY and WAYLAND_DISPLAY unset; fixed by wrapping
that exact test in xvfb-run, without skipping or altering its assertions.
All 18 local Release CTests then passed with no desktop display available.
The new native adapters and OBS33 SDK require hosted qualification. No
Windows/macOS runtime claim, notarization or OBS33 GUI claim is made.

Hosted PR run [45906445233](https://github.com/myrqyry/unscene/actions/runs/45906445233)
passed both Linux legs and uploaded both binary archives and the source
package. All six Windows/macOS legs reached plugin configuration, then
failed because the pinned OBS Qt SDK lacks Qt6TestConfig.cmake. Removed
the unnecessary QtTest dependency, retaining all test assertions: the
row tests send real Qt mouse events and motion tests wait via a precise
timer and event loop. The local configure/build with
CMAKE_DISABLE_FIND_PACKAGE_Qt6Test=TRUE passed all 18 tests; the row and
motion tests also passed on Qt minimal. Native hosted requalification
of this change remains pending.

PR run [45907364027](https://github.com/myrqyry/unscene/actions/runs/45907364027)
passed Linux 32/33, Windows 32, and macOS ARM64 32/33, with five binary
artifacts plus source. Both Intel macOS builds compiled successfully but
portable-source-test segfaulted; Windows 33 timed out downloading the
pinned source. Fixed a dangling QJsonValueRef returned by the nested
transform lookup (compile-time ownership assertion fails before fix),
and expanded coordinate/malformed-input coverage. Linux ASan did not
reproduce the hosted crash, so causality awaits Intel confirmation.
Native downloads now use three bounded attempts for transient network
failures, temporary files and digest verification before publication;
checksum mismatches fail immediately. All 18 local CTests and four
native adapter tests pass. New hosted qualification required.


Hosted main run [45909441018](https://github.com/myrqyry/unscene/actions/runs/45909441018)
completed successfully after the cross-platform fixes. Subsequent license-update
run [45941592511](https://github.com/myrqyry/unscene/actions/runs/45941592511)
passed seven of eight build legs; Linux OBS32 failed at filter-restore-test
with graphics-context teardown warnings and a segmentation fault. This is not
a verified license-related failure. The subsequent scene organization/shortcut
revision had 19 tests and extended existing navigation, row and item-menu tests.


### PR #3 cross-platform repair (December 4, 2026)

[Run 47462746546](https://github.com/myrqyry/unscene/actions/runs/47462746546)
passed both Linux legs, but the Windows and macOS adapter did not build a
renderer for the real canvas test. The caller now builds the matching pinned
D3D11 or OpenGL library and passes its absolute path and core effect data to
the test. No GPU assertions are removed or skipped. Compact inspector sizing
and the fitting-title row fixture also address Windows Qt minimal failures.
Local Linux: 23/23 CTests, five native adapter tests, explicit renderer/data
canvas test, staged installation and 9/9 isolated OBS inspector checks passed.
Fresh hosted matrix evidence remains required.

### Shared native adapter migration

Run 47465563354: both Linux legs passed, Windows row tests passed; macOS
renderer discovery included a dSYM image and Windows libobs effect lookup
required a trailing directory separator (upstream `check_path` concatenates
strings). Move renderer, SDK, Qt and test evidence ownership to the shared
engine at 4664574. Delete the duplicated native bootstrap, verifier, pins
and their local test copy; SDK download regressions are now in shared CI.
Native tests request the actual renderer and verify the effect resolves to
the pinned file or byte-identical installed SDK copy. Compact inspector
labels wrap at 300px even with a larger font. The old packaging layouts,
licenses, source artifact and eight matrix rows remain. Hosted qualification
of this new pin remains pending.

### Standard Linux adapter and responsive inspector

Run [47468234932](https://github.com/myrqyry/unscene/actions/runs/47468234932)
passed all four shared engine producers and six plugin legs (Linux and
all macOS). Both Windows legs passed every test except the enlarged-font
inspector. Reflow paired fields at actual viewport width, keeping
side-by-side controls when they fit. Shared CI pin 9bda9b0 now also
owns the Linux CMake build, stage verification, Rust pack/readback and
tracked-source archive cross-audit. The flat OBS32 archive names remain
unchanged. New hosted run required before full qualification.
