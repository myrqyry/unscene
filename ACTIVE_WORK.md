# Active work

## 2026-12-09 — Source picker category icon ink

- Scoped paint delegate for Add new and Add existing lists. Category glyphs use current row palette ink, including selected/disabled states; full-color artwork and captured snapshots remain unchanged in all icon modes. Cache bounded to 256 variants; no eager hidden-row artwork loading or native model mutation from paint. Preserve original icon assets and custom-artwork precedence.
- RED painted fixed blue category; GREEN 23/23 CTests (palette change, selection, thumbnail and custom-picture pixels, existing 1,000-source lazy artwork regression). Actual OBS Colorway Venusaur Neumorphic picker verified both states against the glyph's opaque-pixel count; 39/39 source-tools checks. Native fixture initially searched the wrong display label, then had an intermittent popup timeout and an arbitrary minimum solid-pixel threshold; corrected label and measurement, no production workaround. Combo-box closed face, dock-tab and exact hover ink remain separate audit targets.


## 2026-12-09 — Row artwork palette consistency

- Monochrome scene/source/category and preset glyphs now share the row's contrast-derived ink; update on palette, selection, branch color, stripe and visibility changes. Explicitly distinguish glyph masks from full-color thumbnails/custom pictures, including asynchronous snapshot delivery. Keep custom artwork precedence and eliminate duplicate category artwork assignment.
- RED missing glyph API; GREEN 23/23 CTests including high-DPI, white initial ink, selection and palette changes, null artwork and thumbnail preservation. Initial native compact probe caught a white-ink sentinel error; explicit invalid QColor fixed it. Real compact mode passed 5/5 checks each with Everforest Hard Perceptual Neumorphic and Catppuccin Latte Blue (four scene/source rows per theme, zero wrong solid glyph pixels). Prior 38/38 source-tools checks passed before final sentinel correction. No full ecosystem icon parity claim.
- Remaining audit candidates: selected/inactive dock-tab glyphs and plugin settings-tab icons use generic text roles; their exact rendered color mismatch is not yet qualified. Preserve intentional logos, status colors and media pixels.


## 2026-12-09 — Viewport-driven source picker artwork

- PRISM-inspired deferred resource initialization, using the existing Unscene picker and shared thumbnail scheduler rather than another capture pipeline. Do not construct existing-source list items on Add new. Resolve and decorate at most 32 visible rows per tick starting at the viewport's first index; retain per-dialog artwork and UUID indexes, and preserve custom artwork priority over snapshots. Empty visible requests retain existing lease-release semantics. Plugin queries and pixmaps remain on the GUI thread.
- RED missing lazy provider and eager hidden-row creation; GREEN 1,000-source Qt regression covering initial tab, viewport scrolling, repeated refresh, custom artwork, search and hiding. Release build and 23/23 CTests, temporary staged install, combined native thumbnail probe 6/6 and source tools probe 38/38 with installed Colorway Venusaur Neumorphic. Real inactive-source pixels, shared cache and released showing lease, unchanged Program and both OBS exits 0. No large-collection timing or active-output performance benchmark. Local branch retained; no live install or push.


## 2026-12-07 — Shared Add existing thumbnails

- Both pickers use Unscene’s existing UUID snapshot cache and bounded idle scheduler. Optional versioned GUI-thread service resolves visible rows, returns copied pixmaps, and queues at most one capture/warm-up per tick; no second GPU capture pipeline. Unscene preserves custom artwork; Aftermarket retains native fallback when service/cache unavailable. Request expiry, collection changes and output guards release showing leases.
- 23/23 Unscene and 60/60 Aftermarket CTests, combined native OBS 6/6 with actual inactive-source pixels in both pickers, identical cache identity, released showing reference and unchanged Program. First test had asynchronous action completion ordering; then ordinary dock warming raced lease assertion. Fixed fixture to await completion and hide dock before checking release. Evidence /tmp/shared-picker-thumb-qualified.log and /tmp/unscene-picker-thumbnails.zwGNI9. No active-output performance benchmark; existing synchronous idle readback remains.

## 2026-12-07 — Anchored, titleless source picker

- Replace bottom-of-dock positioning with invoking control or context anchor, monitor work area, available side space and vertical fallback; preserve collection identity across queued actions. File imports and new-source naming use the same placement policy. Remove redundant heading and close X from the frameless source picker, retaining accessible destination name and Escape dismissal.
- RED source picker layout assertion; GREEN 23/23 CTests and 32/32 native source-tools checks under Colorway Venusaur Neumorphic, including actual popup placement, no title strip, Escape and file creation. Screenshot inspected. Synthetic stacked/negative monitor coordinates tested; actual dual-monitor desktop not exercised. Native OBS exit 0, two previously observed outstanding allocations remain undiagnosed. Evidence /tmp/unscene-chromeless-{full,native}.log and /tmp/unscene-source-tools.8kiFfN/source-picker.png.

## 2026-12-07 — Files view Colorway icon integration

- Native action icons first; active Colorway assets provide chevron (rotated for Back), folder and display where no action class exists. Non-Colorway/missing assets fall back. Add button and menu use themed plus; source-type choices reuse plugin registry/native OBS source icons. Preserve OS file-type icons. Includes existing guarded native undo changes through 0a4f609.
- RED fixture for available Colorway navigation assets; GREEN 23/23 CTests and 30/30 native source-tools checks in actual installed Neumorphic Venusaur theme, including all seven action resolutions, actual file insertion and existing Undo paths. Screenshot inspected at 280 px. First native check exposed display asset not referenced directly by resolved QSS; fixed active-theme detection. Evidence /tmp/unscene-colorway-final-{full,native}.log and /tmp/unscene-source-tools.OqHWaz/files.png.

## 2026-12-06 — Source trash and system Files view

- Independent requests: source shortcut trash uses existing confirmation and exact item identity, with collection guard across deferred action; groups excluded as before. Shortcut grid wraps on narrow widths. Separate top-level Scenes / Files tabs; lazy read-only QFileSystemModel, native icons, directory navigation/history, local URL dragging, file context menu and add dialog with installed source type, destination and visibility. Explicit image/FFmpeg/text/browser file contracts; no arbitrary third-party property guessing, filesystem mutation or scene activation. Pause scene polling and thumbnail warm-up in Files.
- RED old native module failed source tools checks, old row layout failed 200px wrapping; GREEN 23/23 CTests, native OBS 16/16 including cancel, exact shared removal, real filesystem navigation, drag MIME, actual image/WAV/text/HTML source insertion into inactive scene, 280px browser fit, unchanged Program. Screenshot inspected. Existing native preview/selection 22/22 and thumbnail 6/6 regressions also passed. Evidence /tmp/unscene-source-tools-final-{full,native}.log and /tmp/unscene-source-tools.18p597/files.png. Native run reported two outstanding allocations (undiagnosed); no production render performance claim.

## 2026-12-06 — Working automatic thumbnails

- SceneWall reference: AUX_VIEW showing allows inactive scenes to render. Existing Unscene default cached-only had no session thumbnails and ignored inactive video. Default idle-only capture for absent preference, preserve explicit cached-only, one bounded temporary showing lease, viewport eligibility, release on hide/collection/output start, ten-second retry backoff. No program switch or permanent scene warming. Cache snapshots rather than realtime preview; existing custom artwork and compact density remain authoritative.
- RED default policy and native actual pixels 0/3. GREEN 23/23 CTests, isolated native OBS 6/6 with active scene, inactive scene and inactive source exact color pixels, unchanged Program and showing released. Early fixture had insufficient viewport height; corrected to floating 420×720. Evidence /tmp/unscene-thumb-{red,full,float}.log and /tmp/unscene-thumbnail.0FlUyF. No live-output performance benchmark.

## 2026-12-06 — Scene double-click transitions

- Scene header double-click uses existing normal-mode activation (incoming/outgoing override policy); in Studio Mode explicitly selects and transitions the destination through native OBS, validating that Preview is the requested scene and Program differs. Existing activation button remains preview-only. Source Properties double-click and single-click expansion remain unchanged; no callback for organization folders.
- RED row test and two native scene transition cases; GREEN 23/23 CTests and 22/22 native OBS checks on rerun including both modes and source properties; OBS exited 0. First green run passed both transition cases but failed two hover-outline checks; rerun passed both. All three native sessions reported two outstanding allocations. Evidence /tmp/unscene-scene-double-{red-native,green,rerun,full}.log.

## 2026-12-06 — Source double-click properties

- Left double-click on a source title or artwork opens native OBS Properties for the exact configurable item, including inactive scenes. First click retains ordinary selection; second release cannot toggle it back. Scene/folder headers and action buttons retain their own gestures. Queued dialog opening revalidates collection, item identity and source lifetime.
- RED native selection probe 17/19 (both properties cases failed); GREEN 23/23 CTests and 19/19 actual OBS selection/property checks with staged module; clean exit. Evidence /tmp/unscene-double-click-{red,green,full}.log. Live OBS running, no install or push; current checkout feat/scene-folders has the same tree as merged origin/main before this change.

## 2026-12-04 — Responsive transform inspector regression

Hosted run47468234932: four engine builds and six plugin legs passed;
Windows 21/22 both, sole failure enlarged-font inspector 322>276. Real
canvas/graphics tests now pass on every platform. RED Qt minimal 30px
font at fixed 300px: 290>274. Reflow numeric pairs vertically when native
font/style minimum widths exceed viewport; restore horizontal when they fit.
GREEN 274<=274, no horizontal scrollbar, reflow direction checked,
original values/accessibility and horizontal restore verified. Qt minimal
and offscreen pass, 23/23 full Release CTests, staged isolated OBS
inspector 9/9 and clean exit. Actual Windows rerun still required.
Aftermarket mirror not synced.

## 2026-12-04 — Actual shared CI adoption, PR #3

Run 47465563354: Linux 2/2; Windows row tests passed, inspector/canvas
failed; macOS dSYM renderer collision. Shared CI branch
ci/shared-native-test-environment, pin 4664574, now owns pinned SDK
preparation, native renderer selection and Qt/runtime env, CTest receipts
and native staging. Shared tests 11 adapter, 3 CTest, 35 workflow passed.
Removed four duplicated caller SDK/verifier files, including relocated
retry/checksum tests. Native caller declares GRAPHICS_TESTS, CMake flags
and license notices. Preserve eight matrix rows, 23 Linux and 22 native
required tests, flat Linux OBS32 archive and source payload; enable shared
source payload audit. Fixed 300px inspector with wrap-enabled labels and
compact controls (RED 295>274, GREEN 242<=274 at 24px font on Qt minimal).
Full local OBS32 Linux build, 23/23 shared CTest, explicit renderer/effect
canvas test and Qt minimal row/inspector passed. Hosted non-Linux build
and test qualification still needed. Aftermarket shared inspector mirror
not yet synced. No live profile change or production install.


## PR #3 follow-up: canonical native fixture paths

Hosted run 47464701234 at f362d38 passed both Linux legs but all six
native legs failed in the new adapter unit test before SDK configuration.
The locator correctly resolves filesystem aliases; expected fixture paths
were not canonical (macOS /var vs /private/var, Windows RUNNER~1 vs full
name). RED reproduced all three fixture cases locally with symlinked
TMPDIR; GREEN all five adapter tests under the same alias condition.
Production renderer lookup unchanged. Native SDK/runtime qualification
is still pending; previous canvas/inspector/row fixes have not yet run
on hosted Windows/macOS.

## 2026-12-04 PR #3 cross-platform CI repair

Run 47462746546 at 89f27a0: Linux 32/33 passed; both Windows
legs failed inspector, canvas and row tests; four macOS legs failed canvas.
Native adapter built only frontend API/Development component, not graphics.
Build the pinned D3D11 (Windows) or OpenGL dylib (macOS), pass its absolute
path and pinned core effects to the real canvas test; missing or ambiguous
renderer fails, no skipped tests. RED native adapter contract, GREEN 5/5.
Qt minimal reproduced row case 53 (fixture title wider than title slot);
short fitting title retains overlay/geometry checks and independent long-title
elision; numbered failures now print diagnostics. RED wide-font inspector
minimum 311 > viewport 274; compact numeric and checkbox hints GREEN
251 <= 274, original range/precision preserved. Full local Release build,
23/23 CTests, staged install, explicit real OpenGL/data override canvas
1/1, isolated OBS inspector 9/9 with normal exit. Windows/macOS hosted
qualification remains pending. Shared inspector mirror in Aftermarket needs
sync/qualification separately; no production install or profile mutation.
Kilo's gs_stagesurf_t finding is incorrect per pinned OBS graphics.h;
retained correct API. Older icon/cache/material review threads remain open.


## 2026-12-01 Shared perceptual color engine

Adopt the exact native SDR color header from obs-plugin 9917973,
matching Colorway bdb6445; replace coarse chroma reduction with
bounded hue/lightness-preserving gamut fit. Keep Qt adapter and
existing scene hierarchy, selection and contrast policies. RED
saturated-tone reference mismatch; GREEN six Colorway hex references
and all 22/22 CTests including real Qt row raster checks. Full module
build and temporary staged install passed. Isolated OBS 32.2.0
Neumorphic 90s Anime material probe: actual theme, row presence,
distinct scene/source roles and header relief 4/4; exit 0.
Evidence /tmp/unscene-material.iHOEzh (dock.png, obs.log).
No production install, live profile change or push; no claim of
cross-platform/OBS33 runtime qualification. Existing unrelated
untracked Python bytecode retained.


## Shared native inspector — transform component

Extracted the compact native transform editor and precision-preserving draft
model into src/shared-inspector; Aftermarket consumes a pinned mirror. Unscene
keeps its animated drawer, exact inactive-scene targeting, preset format,
conflict checks and undo. Full build and 21/21 CTests passed. Staged package
loaded in disposable OBS 32.2.0; 9/9 native checks passed, including inactive
scene apply, undo/redo, stale draft refusal, discard and lock. Native runner:
tests/native/run-shared-inspector.sh. Embedded source/filter property editors,
filter operations and usage discovery are future shared slices.

## 2026-11-29 Colorway-compatible row contrast

Plain and custom-tinted source rows now resolve text against their actual
idle surface, rather than treating WindowText as universally readable.
Hover faces are fitted against the stable text color when row ink changes,
then interpolated during animation; hidden-source dimming remains bounded.
Tonal controls receive the corrected row ink. RED Qt fixture reproduced
an invisible plain source label; GREEN includes a near-threshold hover
pixel regression. Full local module build and 21/21 CTests passed. No
production install or push. Remaining: native OBS runtime theme-switch
acceptance, tonal button interaction contrast, drop indicators and
translucent/custom artwork backgrounds.

Initial slice: native Qt dock with scene hierarchy, group support, separate activation (Studio Mode preview), per-item visibility/lock, source filters/properties. Poll only while dock visible and rebuild only on changes. Use stable UUID and scene item IDs; no scene data duplication. Next slice: bounded snapshot capture, drag/drop, search and persistence. No live profile edits during development.

## 2026-11-25 first native slice
RED row test failed for missing row.hpp; GREEN 1/1 CTest. Module compiled and linked against installed OBS/Qt. Isolated OBS 32.2.0 profile on Xvfb :283 loaded scene-tree.so; Docks entry present; real color and geometric image snapshots displayed; click Image 3 revealed secondary row; visibility button changed row state; collapse removed children without switching scene. Captures in docs/screenshots. Live OBS untouched. No install into production or push. Snapshot capture is bounded per timer tick and gated by showing/viewport state; synchronous readback not profiled. Cache cap currently clears on reaching 512; improve eviction before large collections. Next: semantic theme-aware icons, actual runtime normal/studio activation and groups, native source add/remove, drag/drop, persistence, search, CI, safe install.

## 2026-11-25 naming
User selected Unscene because SceneTree was already an OBS plugin. Renamed local repository to ~/loam/unscene, CMake target/module to unscene, dock ID to unscene.dock, visible title to Unscene, and documentation/install path/Meristem project identity. Preserved initial runtime screenshots and prior build under ignored build/previous-scene-tree as historical evidence. Clean rebuild, 1/1 CTest, staged install unscene.so, embedded identity and dependency checks passed. No production install or remote publication. Renamed module not yet runtime-smoked.

## 2026-11-25 custom appearance
Added per-source/scene UUID appearance store in OBS module config, automatic or 13 built-in outline icons or imported image/icon, independent row tint/accent, preview, clear/reset/cancel. Shared source occurrences use the same customization. Imported images are bounded and copied as PNG in INI; no external file dependency. Custom art bypasses snapshot capture. RED missing appearance.hpp; GREEN 2/2 CTests (persistent independent UUID settings, import without original file, image aspect/pixels, icon, reset, context invocation). Exact unscene.so loaded in isolated OBS 32.2.0 Xvfb :284; native Docks > Unscene, right-click scene, select Game and purple using actual picker, confirm persisted mode/color, right-click shared Color source and import disposable geometric PNG through actual file chooser, confirm all four shared occurrences display it and persisted custom mode. Screenshot docs/screenshots/custom-appearance.png. Native desktop picker uses system theme (light in isolated session), main editor and rows use OBS theme. Full restart persistence covered by settings unit test, not runtime restart. No production install, no push.

## 2026-11-25 theme-native redesign
Replaced generic stock Qt status and action icons with semantic theme-colored outline glyphs; default source artwork reads native OBS theme QIcon properties with safe fallback. Native list-view style paints selection and hover surfaces. Explicit palette-aware elided text paint fixes stylesheet contrast on selected rows. Separate disclosure, correct thumbnail indentation, compact status and secondary divider, transparent snapshot fallback, theme-change invalidation, Qt-styled file/color dialogs. RED missing theme helper and transparent-pixel check; GREEN 3/3 tests. Actual OBS 32.2.0 isolated Fluffy Dark and Rose Pine Dawn — Pine rendered selected scene and expanded source with readable foreground/background and themed icons; captures in docs/screenshots. Live theme change and updated dialogs not runtime-exercised. Install atomically to avoid truncating a loaded module; production OBS not restarted. No push.

## 2026-11-25 navigation and density
Added case-insensitive hierarchy search across collapsed scenes/groups, preserving ancestors and matched branches; search leaves saved expansion untouched. Per-collection-name expansion persistence (including intentionally all-collapsed), independent scene/source compact/standard/large artwork sizes, compact skips snapshots but preserves custom art. Dirty flag replaces clearing prior model, ensuring empty results render properly. RED missing navigation.hpp and nested matching parent regression; GREEN 4/4 CTests. Actual OBS 32.2.0 disposable Fluffy Dark profile: collapse all, search image and reveal three matching sources, clear and restore collapsed layout; menu sets scene Large/source Compact, expand all; verified INI and actual OBS restart retained both expanded scenes and mixed density. Screenshots in docs. Group search covered by hierarchy unit test, not a real group in fixture. Search uses collection name, not migration on collection rename; nested scene traversal and broader performance improvements remain open.

## 2026-11-25 source management
Added scene hover add and more-actions buttons, searchable separate existing/new source picker with input-type filtering and unique-name prompt; context actions for properties/filters/transform/rename/copy/removal/appearance. Tested actual OBS 32.2.0 inactive Vertical Scene: add existing Color, copy hidden Image 3, paste as reference and independent duplicate, verify saved scene item transforms/crop/visibility/lock and distinct duplicate UUID, remove target reference while keeping original and duplicate, create Color 2 in target scene; current live scene remained Scene throughout. Native OBS paste API enabled but failed to add item to inactive destination in this fixture; replaced Unscene paste with explicit collection-scoped item clipboard, direct atomic scene add with copied transform/crop/scale/blend/visibility/lock. Native copy still invoked; external clipboard paste into Unscene unsupported and native cross-app copy not runtime verified. RED picker test missing implementation; GREEN 5/5 CTests. Source picker and copy screenshots captured from isolated OBS. Direct mutations lack OBS Undo; removal requires confirmation. Groups and nested scenes excluded from copy; group removal and direct add into groups not implemented. Rename and transform actions compiled but not runtime tested. Production profile not modified during tests.

## 2026-11-25 native context menus
User requested native OBS right-click menus rather than replacement menus. Right-click now invokes the actual OBS scene/source context-menu Qt slots for the current editing scene; ellipsis retains Unscene-specific actions. No private binary symbols used. Match the current scene UUID against both frontend editing scene (preview in Studio Mode) and native scene selection; validate the full native source row sequence by accessible names, locate exact owning-scene/item ID/source UUID, then verify native selection before delegation. Inactive/unresolvable targets use safe custom menu; inactive fallback offers explicit activation/preview selection before attempting native menu, never silent scene changes. RED missing native-menu.hpp; GREEN 6/6 CTests incl duplicate-name rows and mismatched model/scene rejection. Isolated OBS 32.2.0 Fluffy Dark verified actual scene and source menus (including nested Scale Filtering), changed Image 3 from Disable to Point and observed checked state on reopening; verified both menus with original Scenes and Sources docks hidden. Inactive Vertical Scene fallback displayed without switching live Scene. Explicit activation path, Studio Mode, collapsed native groups, duplicate-instance selection and native inline rename with hidden dock not runtime-exercised. Native menu relies on runtime-discovered Qt slot and model names, safely falls back if unavailable. Native and Unscene clipboard import still separate. Updated README and screenshot. Production install atomic, no push.

## 2026-11-25 expanded target context menus
User clarified functional parity matters more than exact native menu. Retain actual native right-click when safe; expand direct-target fallback and ellipsis with scene/source projector and screenshot, scene filters, conditional source interaction, item visibility/lock, order, scale filtering, blending mode/method and confirmed reset transform. Direct mutations resolve owning scene/item ID/UUID and save/invalidate scene snapshot; native transform dialog restricted to editing scene. RED missing item-menu.hpp; GREEN 7/7 tests (exclusive checked choices and enum mappings, reset defaults). Isolated OBS 32.2.0 loaded build; expanded inactive Vertical Scene, opened Color 2 context menu and selected Point filtering. Saved JSON confirms only Color 2 changed, all live Scene filters remained Disable, current scene unchanged. Other new menu operations compiled but not individually runtime-tested. Undo, show/hide transitions, advanced transforms, deinterlacing, grouping, scene duplication/removal remain gaps. Atomic install and backup; no push.

## 2026-11-25 motion and row lifecycle
Implemented finite interruptible clipping reveals for secondary rows and small hierarchy changes, temporary opacity effects for branch transitions, animated chevrons, row/toolbar hover feedback, hover action fades and refresh spin. Keyed row reuse preserves unchanged widget instances; changed nodes alone are replaced, theme/collection changes reset presentation. Persistent Off/Fast 90ms/Smooth 150ms; large batches skip structural animation, snapshot capture deferred during layout motion, SVG glyph pixmaps cached. RED missing motion.hpp; GREEN 8/8 CTests incl partial height, reversal, motion off while running, cleanup of transient opacity effect and preference persistence. Isolated OBS 32.2.0 Fluffy Dark actual frame strips show scene collapse/expand and source secondary row expand/collapse; rapid scene toggles settle to correct final layout. Verified final fade build loads and captures motion; selected Off in actual settings menu and confirmed saved duration=0 and expanded layout. Selection highlight intentionally immediate for contrast; native menus/dialogs unchanged. Branch transitions are bounded; rapid structural reversals may rebuild retiring rows rather than reverse their exact trajectory. No frame-time or streaming benchmark; Qt widget animation runs on GUI thread (asynchronous, not worker-rendered). Actual smoke captures retained in ignored build/motion-final. Atomic install, no push.

## 2026-11-25 graphics isolation
User required no interruption of video thread. Audit confirmed UI motion is Qt GUI-side, but existing snapshot.hpp enters shared OBS graphics context and immediately stages/maps GPU texture. Added persistent cached-only default (no automatic rendering or readback) and explicit idle-capture opt-in. Idle capture checks frontend streaming, recording, replay buffer and virtual camera state before scheduling and immediately before capture; refresh preserves cache when blocked. Cached artwork and icons remain available; session cache not yet persisted across restarts. RED missing policy header; full tests cover strict mode, each output gate and preference persistence. No output-start race or streaming frame-time benchmark; direct libobs mutations and explicit native actions still retain their normal OBS costs. No claim of absolute zero resource contention.

## 2026-11-25 native theme geometry
Replaced custom rounded action-button backgrounds and fixed button dimensions with QStyle::CC_ToolButton native painting, CT_ToolButton sizing and style icon metrics; animated glyphs retain rotation and hover fade. Native QToolBar, list-item content sizing and style layout metrics drive dock/row geometry. Separate native button foreground from selected-row text fixes contrast on Colorway's opaque button surfaces. RED stylesheet geometry test failed on old fixed sizing; GREEN 9/9 tests, including stylesheet changes to icon size, padding, row minimum height, button background and corner radius. Isolated OBS 32.2.0 Fluffy Dark and Rosé Pine Dawn — Pine verified visible icons and expanded controls; screenshots captured before final dead-field cleanup (no visual behavior change). Live OBS theme switching not directly exercised; Qt stylesheet changes covered by automated tests. Custom thumbnail density, semantic glyphs, hierarchy spacing rules, accent treatments and animation duration remain plugin decisions. No new graphics-thread operations. Atomic local install; no push.

## 2026-11-25 inspector first slice
Reference: prgmitchell/source-inspector-dock README and CMake/source tree. Independently implemented optional resizable bottom transform inspector, pinned or follow clicked visual items, explicit Apply/Discard, exact per-item identity (parent UUID/item ID/source UUID/collection), locked-item and concurrent-edit guard, persistent named absolute transform presets, native OBS undo/redo callbacks with serialized identity and transform, native Properties/Filters shortcuts. No new graphics capture. RED missing inspector header; GREEN 10/10 tests including serialization, persistent presets, locked UI, draft and untouched-field precision. Isolated OBS 32.2.0 Fluffy Dark: Image 3 X 0→123 via Apply, native Edit Undo→0 and Redo→123 confirmed in saved collection JSON and inspector; pin held Image 3 while another source selected, unpin then click followed selection; inactive Vertical Scene Color 2 X→234 while current scene remained Scene. Actual screenshots captured before final distinct inspector icon change; full suite rebuilt after that. Remaining: embedded native property editor, inline filter stack, usage tracking, settings search, runtime preset and inactive-item undo checks, broader undo coverage and narrow-dock polish. No upstream code imported. Atomic local install, no push.

## 2026-11-25 inspector filter stack and usage
Added native-themed Transform/Filters/Usage tabs, source filter list with stable UUID selection and compatible filter types, add/toggle/reorder/rename/confirmed removal using public libobs APIs, native detailed filter/settings dialogs, direct scene/group instance usage scan on tab entry/refresh (not on every timer tick). Inspector opens for audio-only items with Transform disabled. Filter mutations are shared across source instances and do not yet have native undo. No new snapshot or graphics capture path. RED missing filter-panel.hpp; GREEN 11/11 CTests. Isolated OBS 32.2.0 Fluffy Dark: Color usage lists Scene (4) and Vertical Scene (1) while Vertical Scene collapsed; added Crop/Pad, enabled existing Color correction test via Space, reordered both, removed Crop/Pad; final build loaded and eye button disabled existing filter, renamed to correction; saved collection JSON verified each mutation. Original checkbox is hard to read selected under Fluffy Dark; explicit eye button and disabled text added and runtime verified. Audio-only UI, native edit shortcut, group usage and external concurrent filter mutations not runtime-tested. Embedded property editor, indirect nested-scene usage, searchable property controls and filter undo remain pending. Initial runtime startup stalled before module load; cleaned ten verified leftover Unscene disposable OBS instances from prior tests, restarted successfully. Production profile/session untouched. Atomic local install, no push.

## 2026-11-25 native filter undo/redo
All five inline filter mutations now register OBS native undo actions: add, remove, toggle, reorder and rename. Validated serialized operation payloads; structural restoration uses OBS saved source data and exact filter UUID/index, while simple edits mutate only the relevant field. Collection and source identity guards reject missing or conflicting targets. No program/preview switching. RED missing filter-undo.hpp; GREEN 12/12 CTests. Actual isolated OBS runtime: toggled correction filter and verified Edit Undo/Redo; removed and restored the original UUID and enabled state twice; created Crop/Pad and verified undo/redo with matching UUID/settings; reordered two filters and verified undo/redo restored order; renamed correction and verified both history directions. All saved scene checks retained live Scene. Runtime tested with two ordinary video filters; third-party filter-specific restoration, conflicts, inactive-scene undo and cache invalidation after undo remain unverified. Embedded properties-view is an OBS source-tree INTERFACE target, not an installed stable library; kept native dialog rather than binding private ABI. No new graphics capture. Atomic local install, no push.

## 2026-11-25 undoable sibling source reordering
Added direct mouse drag from unlocked source rows with native theme insertion line; same-owner sibling drops only, disabled during search, no nested QDrag loop or new graphics work. All Unscene reorder controls share exact item-ID/source-UUID sequence operations through libobs and native undo/redo, guarded by collection, sibling membership and expected order. RED missing order.hpp; GREEN 13/13 CTests incl move relative, duplicate identity rejection, malformed undo payload and existing row clicks. Isolated OBS drag from top Color instance after Image 2, verified exact order and native Edit Undo/Redo; inactive Vertical Scene drag reordered Color 2 without touching live Scene; cross-scene drag rejected. Expanded-row move-down and its native undo verified in inactive scene. Screenshot shows theme-derived insertion indicator. Group-internal drag, locked/search rejection and context menu ordering not individually runtime-tested; no cross-parent transfers, auto-scroll, drag ghost or scene ordering yet. Undo intentionally skips conflicting sibling sequences. Atomic local install, no push.

## 2026-11-25 source action placement
User requested swapping Filters and Lock in source rows. Filters now occupies the hover action slot, Lock/Unlock the expanded secondary slot. Retains native filter dialog and item-specific lock behavior; locked icon no longer always visible on collapsed rows. No new motion or graphics operations. Full CTest suite passed; atomic install verified by binary comparison. Actual OBS click-through not repeated for this placement-only change. No push.

## 2026-11-25 source hover order
User requested Properties, Filters, Visibility left to right. Reordered existing action declarations only; hidden-source visibility icon remains persistent at right edge. Secondary controls unchanged. Full CTest suite passed and atomic install verified. Placement not separately runtime-tested.

## 2026-11-25 portable filter transfers
Source Copy reference inspected (exeldro/obs-source-copy master source-copy.cpp, GPL-2.0). Chose independently implemented integration using public OBS saved-source JSON, no imported upstream code or second plugin dependency. Single-filter transfer matches native Source Copy raw saved filter format; stack uses versioned Unscene envelope in enum/display order. Inspector Copy / Paste menu supports single/stack clipboard and JSON file import/export, 8 MiB/128 filters limit, shape/type checks, fresh UUIDs, collision-safe names, confirmation including private-settings warning and preview, append-only policy, rollback of newly attached filters on load failure. Individual native undo registrations per pasted filter. RED missing portable-filter.hpp; GREEN 14/14 CTests. Isolated OBS runtime copied actual Crop/Pad and color correction stack, pasted both back to same source with original settings/order and fresh identities/names; saved collection JSON verified all four filters, native Undo removed last pasted filter and Redo restored same UUID. Initial UI smoke attempt selected wrong action due timing/menu keyboard navigation, corrected by direct clicks. File-dialog round trip, actual separate Source Copy plugin interoperability, cross-collection clipboard, incompatible/rollback runtime and third-party dependencies remain unverified. External referenced files are not packaged/remapped. Full portable scene/source support and batch undo remain pending. Final minor default export filename change rebuilt and retested. No graphics capture added. Atomic local install; no push.

## 2026-11-25 portable individual sources
Extended the portable transfer workflow to regular scene input items. Source Copy-compatible single-source JSON wrapper (native OBS source data and item transform fields, plus lock), clipboard and JSON file actions in source/destination scene ellipsis submenus. Independent source and filter UUIDs, unique destination name, installed/compatible type preflight, reject nonduplicable types and unsupported groups/nested scenes/show-hide transitions, explicit trust confirmation, strip hotkey bindings, retain native settings/filter order and existing ItemCopy transform/crop/visibility/lock/scale/blend behavior. Native undo removes the exact imported item, redo restores its original source UUID, filter UUIDs and item ID when nonconflicting. RED missing portable-source.hpp; GREEN 15/15 CTests. Actual isolated OBS 32.2.0 clipboard copy of Color with Crop/Pad and color correction; imported as Color 3 into inactive Vertical Scene, original source/filter settings and order matched, distinct UUIDs; native Edit Undo removed item and Redo restored exact serialized item and source/filter UUIDs; live Scene unchanged. Fixture used default transform; nondefault transform/crop/visibility/lock codec covered by unit test. File dialogs, separate Source Copy plugin interoperability, actual cross-collection transfer, third-party types, and nondefault transform runtime import unverified. External dependencies not bundled or remapped. Recursive scene transfer remains next. No new snapshot capture or frame processing. Atomic local install, no push.

## 2026-11-25 everyday editing polish
User chose to leave portable transfers at their current scope and continue other Unscene improvements, not move the work into Aftermarket. Added native OBS history for source visibility and lock (hover/secondary and Unscene menu), scale filtering, blending mode/method, and reset transform. Field-specific undo verifies expected value plus collection/parent/item/source identity, avoiding unrelated state changes. Reset reuses inspector transform undo path. Fixed inspector splitter reset on selection change while already open; close/reopen still uses default size. RED missing item-state.hpp; GREEN 16/16 CTests. Isolated OBS 32.2.0: inactive Vertical Scene Color 2 visibility true→false→Undo true→Redo false, full saved original item equality on Undo; lock false→true→Undo false, visibility retained. Live Scene remained unchanged. Dragged splitter from y426 to y316 and selected another source; actual screenshots confirm same split and new inspector target. Scale/blend/reset history not individually runtime-tested; no new graphics capture or per-frame work. Atomic install, no push.

## 2026-11-25 drag auto-scroll
Added bounded edge-proportional drag scrolling on the GUI thread, using a 25 ms timer only when a drag can scroll. Neutral center, pointer must remain inside viewport, insertion target recalculated after scrolling, stop on bounds/release/cancel/hide/row rebuild/shutdown. Cancelled press cannot trigger a spurious selection on release. Same-parent/locked/search/collection constraints and native order undo preserved; existing snapshot suppression during dragging retained. RED missing drag-scroll.hpp; GREEN 17/17 CTests incl edge direction/speed/outside/short viewport and cancelled row gesture. Actual OBS 32.2.0 isolated 29-item fixture: held mouse at lower edge without movement, screenshots show list scrolling farther, moved only top item ID 119 down into previously offscreen siblings, native Undo/Redo restored complete original/reordered item JSON, current scene unchanged. Upper-edge behavior covered by unit test but not independently runtime tested. Animated row displacement and scene ordering still pending. Atomic install, no push.

## 2026-11-25 polished reorder motion
Added bounded, interruptible real-widget position transitions via ReorderLayout. Stable order-only updates animate from current visual positions to authoritative Qt layout positions; Off/Fast/Smooth duration respected, Qt layout invalidation handled, settle on new drag, motion disabled, hide and shutdown. Moved row raised, theme-derived opaque surface prevents transient overlapping text; no video capture, new GPU work or scene-state interpolation. Limits: stable order-only, <=96 visible rows and <=32 moving widgets; mixed structural changes settle directly. RED motion-test missing reorder-motion.hpp; GREEN 17/17 CTests, including actual intermediate geometry, layout reactivation, final position, explicit finish and disabled motion. Actual isolated OBS 32.2.0 Fluffy Dark frame strip initially showed translucent overlap; corrected and recaptured final strip (build/reorder-motion-final/strip.png), showing clean occlusion and final position. Expanded-row Move down changed only expected two sibling positions, native Undo/Redo restored exact item JSON. Drag-drop uses the same order update path but animated drop not separately runtime tested; live theme switching during animation and stream frame-time impact not benchmarked. Atomic install, no push.

## 2026-11-25 inspector motion polish
Added InspectorDrawer clipping wrapper and animated splitter sizing; content stays at full height while opening/closing, remembered manual height retained within dock session, reverse/finish/Off supported. Subtle incoming tab fade via temporary Qt opacity effect removed on settle or rapid switch; transform draft preserved. Closing disables stale controls; collection invalidation closes immediately. Motion settles on dock hide/shutdown/theme change; optional idle snapshot capture suppressed during panel/tab motion. Corrected preexisting invisible Properties/Filters text shortcuts seen in Fluffy Dark screenshot, moved them into header with existing native GlyphButtons. RED missing inspector-motion.hpp and missing named shortcut controls; GREEN 17/17 CTests including intermediate drawer geometry, reversal, remembered height, instant mode, tab interruption/effect cleanup, draft preservation and shortcut callbacks. Actual isolated OBS frame strips in build/inspector-motion-smoke (open, tabs, close, reopen) demonstrate animated split and tab fade; manually resized from splitter y426 to y316 and close/reopen restored y316. Final header build separately loaded in OBS and screenshot confirmed both icons visible; native dialog click-through not repeated. No new OBS graphics capture, render callbacks or per-frame video work; Qt UI animation CPU cost not benchmarked during streaming. Panel height remembered in session only, not persisted across restart. Drag ghost/displacement during drag remains pending. Atomic install, no push.

## 2026-11-25 dynamic scene surfaces
User requested scene-colored source areas, rounded/circular shapes, then specifically Material 3 Expressive dynamic-color principles. Replaced initial RGB tint prototype with theme-anchored OKLab tonal roles: low-chroma branch container, stronger header, individual contrast-checked accent, paired foregrounds (4.5:1 for base role surfaces; 3:1 for markers). Preserve scene seed hue, native selection highlight and ordinary Qt button paint; circular clipped disclosure/activation/add buttons with native metric sizing. Rounded branch ends, contiguous rows, subtle hover state layer; source accent no longer recolors full row. Uncolored scenes use theme-derived neutral. Per-row role cache recalculates on palette/seed changes, no graphics capture. Explicitly adapted Material principles, not exact HCT or official Expressive variant. RED missing branch/circular/tonal APIs; GREEN 17/17 CTests including contrasting seed colors in light and dark palettes, rounded surfaces and circular geometry. Isolated OBS 32.2.0 Fluffy Dark and Rose Pine Dawn Pine screenshots of two expanded pink/teal scenes and shared gold-accent source (build/tonal-final-{dark,light}/both.png). Final small accent contrast guard rebuilt and full suite passed; final guard not separately recaptured. Nested-group inheritance follows displayed root scene but not individually runtime-tested; live theme switching, contrast during transitional native hover/selection and streaming frame-time not independently measured. No live appearance values changed. Local install, no push.

## 2026-11-25 theme-default tonal surfaces
User clarified theme-based scenes should also receive dynamic colors. Default seed now uses OBS palette Highlight rather than Base; nonselected default scene headers use the same tonal roles and hover state layer as custom scenes. Custom seeds retain priority, no custom appearance settings written. RED default seed equivalence failed; GREEN 17/17 CTests including actual header/child pixel rendering after palette changes and custom-seed preservation. Test fixture explicitly removes hover state when checking exact pixels. Isolated OBS Fluffy Dark screenshot (build/theme-seed-smoke/both.png) confirms default pink-theme branch alongside custom teal branch. Live OBS theme switching not separately exercised; Qt palette-change behavior tested. Atomic install, no push.

## 2026-11-25 live scene indicator
Replaced LIVE text with persistent circular broadcast glyph in the activation slot, using native theme paint and accessible tooltip. Inactive arrows remain hover-only. Active scene is status-only in normal mode and when already previewed; Studio Mode can select the program scene for preview when needed. Existing PREVIEW text retained. RED missing addSceneActivation API; GREEN 17/17 CTests including leave persistence, normal live no-op, Studio activation and inactive hide. Isolated OBS Fluffy Dark before/after screenshots in build/live-button-smoke show the live icon moving from Scene to Vertical Scene following activation and remaining visible after mouse leaves. Saved collection JSON had not updated during the smoke test; runtime frontend program state inferred from the actual rendered program indicator, not persisted state. Studio Mode behavior covered by widget tests, not separately exercised in live OBS. Atomic local installation, no push.

## 2026-11-25 hidden source dimming
Per-item visibility now reduces artwork opacity to 72% and blends label ink up to 20% toward its tonal surface, limiting dimming to maintain 4.5:1 contrast when the base palette permits. Scene surfaces, individual accent markers, action buttons and hit targets remain unchanged. Artwork uses direct Qt painting, no graphics effects or capture. Applies to explicitly hidden scene items, not inferred ancestor visibility. RED missing setSourceVisible API; GREEN 17/17 CTests including actual artwork paint, label contrast, selection, persistent eye and restoration. Isolated OBS Fluffy Dark before/visible screenshots (build/hidden-row-smoke) verified toggling Image 3: artwork and text pixels changed, sampled background and neighboring row exactly unchanged. Light-theme runtime capture not repeated. Atomic local install, no push.

## 2026-11-25 tonal row controls
User requested nicer icons and chevrons instead of gray circles. Scoped GlyphButton tonal mode to Unscene hierarchy rows: surface-aware contrasting glyphs, transparent rest, rounded/circular hover and press state layers, keyboard focus outline, filled inverse-tonal live indicator. Retained native metric sizing, existing animations, hit targets, and ordinary native button painting outside hierarchy. Hidden-source eye remains full-strength. RED missing setTonalColors; GREEN 17/17 CTests including actual pixel paint over an explicitly gray native stylesheet, hover layer and filled live indicator; existing ordinary native button theme tests remain passing. Isolated OBS Fluffy Dark pink/teal scene screenshots (build/tonal-controls-smoke/both.png and rest.png) verified gray discs removed, persistent live/eye and hover-only action icons. Light-theme runtime and keyboard focus not separately exercised. Atomic local install, no push.

## 2026-11-25 public-preview preparation
User approved preparing Unscene for a public preview, not changing repository visibility. Added GPL-2.0-or-later LICENSE and NOTICE (OBS/Qt, inspector and Source Copy inspiration, Material tonal principles, shared CI provenance, voluntary AI collaboration acknowledgment). README reorganized and detailed guide preserved; stale screenshots removed from current tree (history retained), actual current dark/light hierarchy and inspector captures added. Pinned public obs-plugin-ci workflow at afeed7458c9fa5da341cc464042fa0f878ecf33c, caller-owned Linux OBS 32.2.0 only, 17-test floor, binary and corresponding source archives plus checksum manifests. SDK preparation reused from obs-ui-augment 4530772. Fresh Release configure/build 17/17 tests; staged install in isolated Xvfb OBS profile loaded successfully; light-theme capture verifies tonal controls. Studio Mode runtime: clicked Vertical Scene arrow, preview label moved to Vertical Scene while Program: Scene and persistent live icon stayed unchanged; right-click Color 2 opened native OBS context menu in preview scene. Existing system-wide OBS plugins still loaded (not pristine OS); native context menu background in custom light theme is dark, inherited from OBS/theme rather than Unscene. History basic credential/path scan and screenshot review found no obvious secrets. No full cross-platform qualification, stream performance benchmark or comprehensive security audit. CI driver local verification and hosted qualification tracked separately. Repository must stay private until explicit publication decision.

## 2026-11-25 PR #1 review follow-up
PR reviewed at fcb5f61: hosted CI run 45753113080 did not start because GitHub Actions budget prevented execution (not a code/build failure). Codex filter restore callback confirmed against libobs and reproduced with a registered fixture source/filter: serialized value 73, parent and final index 1, callback absent before fix and exactly once after attach/reorder in the fixed path. Kilo checkbox signal reproduced by editing tooltip/name; restricted model dataChanged to CheckStateRole, respecting blocked list during repopulation and rapid opposite check state changes. Replaced 512-entry whole-cache flush with Qt QCache LRU, retained QPixmap storage and original capture safety gates; tested bounded eviction and retained recently accessed entry. Named max drag scroll speed. Declined increasing snapshots per tick or removing the immediately pre-readback output guard (intentional graphics safety); QSettings already retains a settings instance, render occurs only on changes, not every poll, so no speculative appearance cache; 96-node bound counts flattened expanded/search-visible hierarchy rather than full collection, matches deliberate UI motion budget; 400ms cadence stays fixed and documented. RED real filter callback + tooltip regression, missing cache test API; GREEN 18/18 tests in final Release build, CI floor raised to 18. Actual third-party filter undo and >512-source UI/GPU behavior not separately smoke-tested; native callback test is real libobs without graphics initialization, not full OBS UI. PR #1 was merged by user/another actor during investigation; remote main now fcb5f61. Preserve local follow-up commit, no direct push to merged main, no visibility change or release.

## Cross-platform CI candidate — 2026-11-26

Latest hosted Linux run 45905573913 compiled the real OBS32 SDK and plugin,
17/18 tests passed; filter-restore-test failed only at obs_startup (no X display).
Reproduced locally headless, wrapped that exact test with isolated Xvfb, 18/18
local Release CTests passed without DISPLAY/WAYLAND_DISPLAY. Expanded existing
immutable shared workflow to full eight jobs, caller adapter retained.
Native SDK bootstrap adapted from qualified Streaming Media 875f6b1; preserve
legacy Linux32 archive and SDK recipe, new OBS33/Windows layouts and macOS
bundles, enforce test floor and no skipped tests. Native adapter fixture tests
pass; actual non-Linux and OBS33 hosted builds pending. No release or merge.

## Native Qt SDK compatibility follow-up
PR #2 run 45906445233 (and dispatch 45906027914) passed both real Linux
OBS32/33 builds/tests/packages, failed all six native Windows/macOS legs
at plugin CMake configure: pinned OBS Qt lacks Qt6TestConfig.cmake.
Local RED with CMAKE_DISABLE_FIND_PACKAGE_Qt6Test=TRUE reproduced the
failure. Removed unused QtTest includes/links; replaced only the two
actual uses with normal Qt mouse events and a precise timer/event loop.
No assertion or test removed. GREEN full local Release build with
QtTest disabled, headless 18/18 CTests, row/motion also pass on minimal.
Hosted native qualification pending. No OBS install, merge or release.

## Intel macOS and native download follow-up
Run 45907364027: 5/8 platform legs passed, both Intel macOS compiled then
portable-source-test segfaulted (17/18); Windows33 source download timed
out. Fixed definite dangling QJsonValueRef from temporary nested object
in portable-source.hpp; RED ownership static_assert, GREEN by-value
lookup, expanded round-trip and malformed coordinate coverage. Linux
ASan did not reproduce crash; hosted Intel confirmation pending. Added
bounded native download retries with temporary verified publication and
immediate checksum failure. RED timeout/corrupt-file tests, GREEN 4/4
adapter tests and 18/18 headless local Release CTests. No merge/release.

## 2026-11-27 organizational scene folders
Reference: TheThirdRail/scene-tree-view README and tree model; independently authored, no imported code. Added presentation-only nested folders, UUID-backed scene membership, collection-name-scoped settings, toolbar creation, folder context actions (create subfolder, rename, appearance, move, remove while promoting contents), scene More actions → Move to folder, folder-aware search and expansion, with bounded depth and cycle rejection. Native scene order, source identity and activation remain unchanged. RED missing scene-folders.hpp; GREEN 19/19 CTests, full module build and staged installation. Isolated OBS 32.2.0 Studio Mode: created streaming/gameplay folders, moved the actual program Scene into gameplay, expanded its sources, collapsed streaming then searched image and found matching descendants, cleared search and removed streaming (gameplay promoted with contents intact). Native saved collection retained current_program_scene=Scene, current_scene=Vertical Scene and both scene-order entries. Restarted with exact final staged binary; folder, membership and expansion restored and program/preview unchanged. Captures in ignored build/scene-folders-smoke. No production install or push. New branch feat/scene-folders based on clean ci/cross-platform HEAD 98c4453 to preserve CI changes. Remaining: scene/folder drag and native scene ordering, folder history/undo, full native scene management and transition overrides; folder metadata does not travel with collection export or migrate on collection rename. No new graphics capture or frame processing; streaming performance not benchmarked.

## 2026-11-27 organizational tab presentation and typography
User clarified tabs must not switch actual OBS scene collections: reuse existing folders with a different presentation. Root folders now render as native theme-aware scrollable tabs, with Unfiled for unassigned scenes, plus creation, overflow picker, context rename/nested folder/move/appearance/remove/duplicate structure (no scene duplication), live-tab icon, preview tooltip, persisted selected tab per real collection, tab-local search and expand/collapse. Existing UUID membership and nested folder data unchanged; no OBS collection-switch API used. Theme-derived role fonts for scene/source/tab/status (90% status size with point/pixel support). RED missing tab identity/storage/structure methods; GREEN 19/19 CTests and staged installation. Actual isolated OBS 32.2.0 loaded previous folder data as tabs, switched Unfiled/gameplay, restored expanded gameplay sources after switching away and collapsing Unfiled, created recording tab, moved actual Vertical Scene into recording, used overflow to return to gameplay and renamed it streaming. Saved collection confirmed current_program_scene=Scene, current_scene=Vertical Scene and both native scene-order entries unchanged. Screenshots in ignored build/scene-tabs-smoke. Selected tab persisted to INI and tested by store reload; runtime restart, duplicate/remove/subfolder tab actions, narrow overflow scroll arrows, live output performance, and light theme typography not individually runtime-tested. No production install or push. Remaining scene/folder drag ordering and undo are separate work.

## 2026-11-27 organization drag and history
User requested further user-facing improvements. Added native tab dragging with one saved reorder per completed gesture and fixed Unfiled position; accessible menu move left/right; scene and nested-folder drag onto eligible tab/folder with drop outline, collection and cycle guards, existing source drag unchanged. Separate 64-entry collection-session organization history (undo/redo of membership, creation, rename, removal, duplication and reorder; not navigation or appearance). RED missing reorder/history APIs; corrected a test fixture to explicitly check that deleting a duplicated root promotes its child; GREEN 19/19 CTests and staged installation. Actual isolated OBS 32.2.0: previous active tab restored on launch, reordered recording before streaming via actual drag, moved Vertical Scene onto streaming tab, undo/redo verified membership snapshots, two undos restored original tab order and membership. Created overlays folder, dragged actual Scene onto it, dragged populated folder onto recording and verified nested scene and live-tab indicator followed while program and preview stayed unchanged. Screenshots and INI evidence in ignored build/scene-organization-smoke. No production install or push. Native scene order inside a tab remains unchanged. Search disables row dragging; history is session-local and does not restore appearance/expansion or tab selection. Reorder persistence verified in INI, not a second restart. Light theme, interrupted gestures, actual streaming performance, and other platform runtime remain unverified.

## 2026-11-27 second-row editing shortcuts
User requested in/out transitions on scenes and sources plus transform/blending shortcuts. Scene title selects second row; disclosure independently expands. Visual source shortcuts directly open transform inspector, native show/hide transition dialog and blend mode/method menu. Native item transitions serialize independently per item; guarded OBS Undo registered for transition type/duration. Scene In writes native destination override; Out is a documented Unscene-only fallback for explicit normal-mode activation when destination lacks override, restoring exact private setting values afterwards; no native Studio Mode/hotkey interception. RED missing policy/row helpers; GREEN 19/19 CTests, built and staged. Actual OBS 32.2.0 disposable profile: clicked scene secondary in/out controls, set incoming Fade and outgoing Cut, assigned Image 3 native show/hide Fade (both duration 300), selected Multiply via secondary blend, opened transform inspector. Normal-mode explicit switch to Vertical Scene completed, its private_settings remained empty and global Fade remained selected. Out animation itself not frame-measured; Studio Mode preview behavior preserved. Final refinement explicitly selects Transform tab; compiled/tested, not individually runtime-verified. Scene override undo, source transition property undo, full outgoing coverage across native OBS controls and visual timing tests remain open. No production install or push.

## 2026-11-27 navigation extras and native scene creation
Added persisted collection-scoped pinned scenes (first in sibling tier, global jump menu), all-tabs search toggle with hierarchy, descendant scene counts on tabs, tab accent dot via existing appearance settings, scene drag reorder and menu up/down within sibling/pin tier (presentation-only; organization undo), native scene creation and duplication with shared source references without activation. RED missing navigation/model helpers; GREEN 19/19 CTests and staged installation. Real isolated OBS 32.2.0: pinned Vertical Scene, created Vertical Scene copy (new scene UUID, matching source UUIDs), created empty testscene, count updated 2→4, reordered copy before testscene, switched to empty streaming tab and searched image across tabs, selected Vertical Scene via pinned overflow and returned to recording tab with search cleared. Saved OBS scene remained Vertical Scene throughout; folder and navigation INI verified. Accent dot compiled but not individually runtime-tested; no restart verification of this exact build, no native scene creation/duplication undo (organization undo only restores membership), native scene deletion remains native-only. No production install or push.

## 2026-11-27 production install and publication
User explicitly requested install, docs refresh and push. Integrated origin/main (including GPL-3.0-or-later license change) without conflicts; updated current usage/README/NOTICE/CI evidence and cropped disposable-profile screenshots; raised hosted test minimum to 19. Release configure/build, 19/19 CTests and 10 consecutive local filter-restore-test runs passed; staged license and dependency check passed; staged module byte-identical to previous isolated OBS runtime-tested module. Atomically installed matching binary and GPL-3 license into existing OBS32 plugin directory, preserving previous installation at /home/myrqyry/loam/unscene/build/production-backup.EOIpMY. Existing production OBS process was not restarted; new module loads at next restart. No changes to production scene collection or plugin preferences. Latest previous hosted run 45941592511 had seven passing legs and Linux32 filter-restore-test teardown crash not reproduced locally; next hosted run will qualify this revision. Publishing to main by non-force fast-forward.

## 2026-11-27 compact row polish
User requested less padding, larger scene font, far-right live/activate and smooth rounded corners. Scene/folder titles are 115% of theme base; source font unchanged. Reduced row/dock spacing and hierarchy indentation without shrinking native action buttons; preserve explicit native theme minimum height. Activation remains rightmost even when later hover actions are inserted. Selected surfaces use antialiased rounded paths with native palette highlight instead of raster clipping native square paint; larger radius and inset divider. RED row typography/position/geometry tests; first implementation exposed native min-height regression in theme-test, corrected with zero-content native size floor. GREEN 19/19 CTests. Actual isolated OBS 32.2.0 dark screenshot confirms scene font emphasis, rightmost live/activate and smooth rounded headers/branch ends. Updated usage and current dark capture. Exact staged binary atomically installed and compared in production; backup at /home/myrqyry/loam/unscene/build/row-polish-backup.oWzmvX. Production OBS not restarted. No push. Latest appearance not runtime-tested in a light theme or other platforms.

## 2026-11-27 compact source inspector
Tightened the source inspector with single-line elided source heading, icon pin/close and preset actions, explicit accessible labels/tooltips, compact responsive paired numeric editors with six-decimal precision retained and trailing zeros removed, shorter labels and inactive bounds details hidden without deleting stored values. Status shares Apply/Discard row; filter tools consolidated into a single icon toolbar with rename and transfer menu; usage refresh moved to its header. RED/GREEN inspector/filter tests and final 19/19 CTests. Actual OBS 32.2.0 dark isolated runtime inspected Transform, resized drawer to show crop fields with Bounds None, Filters and transfer menu. Light theme and populated filter-stack UI not separately exercised in this exact runtime. Exact tested binary atomically installed; backup at /home/myrqyry/loam/unscene/build/inspector-compact-backup.DmIRT3. Production OBS not restarted; no push. Documentation and inspector screenshot refreshed.

## 2026-11-27 compact inspector follow-up verification
Exact installed 8e06caf module matched isolated OBS 32.2.0 test binary. Native Yami Light theme verified with actual transform controls and rounded scene surfaces. Added a real Color Correction filter from compact add toolbar, disabled it using eye button (saved OBS collection confirmed enabled=false), verified More filter actions enabled for selected filter. Resized floating Unscene to 300 logical pixels via isolated X display; Transform and populated Filters both fit with no horizontal overflow. Captures added to docs. No production configuration changes, binary changes or push. Other platforms and live theme switching remain unverified.

## 2026-11-27 Aftermarket notes and alternating backgrounds
Shared Aftermarket v1 note format (scene/source UUID, placement UUID+owner+item, filter UUID+owner) via sibling plugin config, atomic expected-text saves with lock and file watcher, circled info badge/tooltip, More actions and inspector filter notes. Standalone supported; no binary dependency. Inherit Aftermarket listRows enabled flags, custom colors and strength with separate local scene/source override, tonal accents and selection contrast retained, source parity restarts at each scene branch. RED missing APIs, GREEN 20/20 CTests. Isolated OBS 32.2.0 showed note badges/stripes, edited existing source note and confirmed disk, external removal updated badge. Both actual staged plugins loaded in second isolated profile; external atomic add showed note on native Scenes and Unscene simultaneously, clearing it via Unscene removed both badges, unrelated scene note retained. Filter/placement editor interactions not separately exercised in native OBS; format and source editor tested. Runtime captures build/shared-notes-smoke and build/shared-notes-both-smoke. Exact tested module installed atomically, backup /home/myrqyry/loam/unscene/build/shared-notes-backup.fRTfs8; production OBS not restarted, no push. Docs, attribution and CI minimum updated.

## 2026-11-27 expandable scene cards
Entire non-button scene header toggles its persisted hierarchy, including padding, artwork, status and empty shortcut space. Chevron follows same path; expanded scene transition shortcuts appear together with the sources. Explicit buttons, indicator-only live glyph and drag gestures remain separate; pinned jump opens its target. Contiguous tonal card surfaces have rounded outer corners, square header/body joins, flush stripe bands and preserved notes/accents/selection. Search remains expanded. RED missing card path API; GREEN 20/20 CTests including header padding/status/shortcut click, note/live actions, drag dispatch and rendered corner pixels. Actual OBS 32.2.0 isolated smoke verified title collapse, padding expand, joined striped card, note action and unchanged native program/preview/scene order; captured build/scene-cards-smoke. Light-theme and drag runtime not separately checked this pass. Exact staged binary atomically installed; backup /home/myrqyry/loam/unscene/build/scene-cards-backup.QctS26. Production OBS not restarted, no push.

## 2026-11-27 scene filters and projector utilities
Added scene second-row Filters and Projector shortcuts plus visual-source hover Projector shortcut, shared context projector menu. Native windowed/fullscreen retained; compact monitor and large review fit source aspect and screen available geometry using Qt saveGeometry with OBS public frontend API. UUID/collection and screen revalidation, no automatic projector rendering, no private window-class dependencies. RED missing projector policy; GREEN 20/20 CTests including landscape/portrait/small-screen sizing and Qt geometry round-trip. Actual OBS 32.2.0 isolated run opened Filters for inactive Scene, compact native Scene projector 320x225 and large native Color source projector 960x540 concurrently. Collection program/preview/order unchanged. Evidence build/projector-tools-smoke. Fullscreen, multi-monitor and portrait runtime not individually tested; rendering overhead unbenchmarked. Exact staged binary atomically installed; backup /home/myrqyry/loam/unscene/build/projector-tools-backup.yPV4KN. Production OBS not restarted, no push.

## 2026-11-27 single-tab strip visibility
Default-on persistent Hide tab row when only one tab option. Entire strip hides when only Unfiled exists, reappears when a tab is added, and hides again when last custom tab is removed. Settings retain New scene tab and All scene tabs / pinned scenes access; hidden tabs cannot receive organization drops. RED navigation preference/policy test; GREEN 20/20 CTests. Isolated OBS 32.2.0 runtime verified default hidden, manual override visible, restored hidden, creation of second tab reveals strip and undo hides it again. Evidence build/single-tab-smoke. Exact tested staged binary installed atomically; backup /home/myrqyry/loam/unscene/build/single-tab-backup.uUh6yw. Production OBS not restarted, no push.

## 2026-11-27 match Aftermarket Add Source
Unscene's own destination-safe source picker now follows Aftermarket compact popup (Add new first, click-to-create, type-filtered existing list with search, multi-select references, shared initial visibility, native theme icons/cached artwork only, bounded placement and close). No native scene activation or additional capture. Existing sources resolved by UUID before batch mutation; failed batch rolls back added items. RED picker layout/choice/visibility tests; GREEN 20/20 CTests. Actual OBS 32.2.0 isolated runtime: popup and combo working, selected Image and Image 2, unchecked visibility, added both hidden shared references to inactive Scene; new Color 3 created via type/name and opened native properties. Native program/preview/scene order preserved. Evidence build/matched-picker-smoke. Native recent list, nested scene/group creation and add-source undo not implemented; light-theme and other platform runtime not separately tested. Exact tested staged binary atomically installed; backup /home/myrqyry/loam/unscene/build/matched-picker-backup.DgJWva. Production OBS not restarted, no push.

## 2026-11-27 tighter left indentation
Left dock margin 1px, base row inset capped at 4px, hierarchy step 6–8px (previously at least 11px and commonly larger). Right/vertical spacing, artwork, button sizes, card geometry and hierarchy behavior unchanged. RED existing row geometry regression; GREEN 20/20 CTests, including three nested levels and reclaimed label width. Native OBS 32.2.0 isolated visual inspection at 440px and 300px dock widths confirmed compact joined cards, intact shortcuts and note/visibility indicators; scene title collapse/reopen tested. Nested folders/groups geometry tested in Qt, not separately in native OBS. Evidence build/compact-indent-smoke. Exact staged binary atomically installed; backup /home/myrqyry/loam/unscene/build/compact-indent-backup.hFPJ0u. No production restart or push.

## 2026-11-27 source projector shortcut placement
Moved video-source projector from first-row hover actions to expanded secondary row after blending. Scene projector and context menu unchanged. Full suite 20/20 passed. Isolated native OBS 32.2.0 verified expanded Color source, second-row projector menu, native 320x180 compact projector window, and all eight source shortcuts fit at 300px dock width. Audio/video combined source and other platforms not separately runtime tested. Evidence build/projector-second-row-smoke. Exact staged binary installed atomically; backup /home/myrqyry/loam/unscene/build/projector-second-row-backup.oSsTDp. Production OBS not restarted; no push.

## 2026-11-27 centered larger scene titles
Scene-only title painting centered on card where room permits, clamped to the safe title slot, up to 20% larger than previous scene title font with height-aware fit. Existing layout font and geometry retained; sources/folders/buttons/thumbs unchanged. RED missing presentation API; GREEN 20/20 CTests including exact layout geometry, text size, centering, narrow elision and source alignment. Native OBS 32.2.0 isolated visual inspection at 440px and 300px confirms larger centered titles, unchanged row boundaries and controls, safe narrow elision. No other theme/platform runtime tested. Evidence build/centered-title-smoke. Exact tested staged binary installed atomically; backup /home/myrqyry/loam/unscene/build/centered-title-backup.7t7JiX. No production restart or push.

## 2026-11-27 scene artwork first and hover-only chevron
Actual scene rows place artwork first, disclosure beside it with retained layout slot and existing hover animation. Hidden chevron ignores mouse input, body/artwork click still expands/collapses, folder and group disclosure unchanged. RED missing API; GREEN 20/20 CTests including stable artwork/title/height geometry and separate body/disclosure actions. Actual isolated OBS 32.2.0 verified resting and hovered headers, clicking chevron to collapse and artwork to reopen, stationary centered title. Evidence build/hover-chevron-smoke. Thumbnail image mode and other themes/platforms not individually runtime-tested. Exact tested staged module installed atomically; backup /home/myrqyry/loam/unscene/build/hover-chevron-backup.MgAnAm. No production restart or push.

## 2026-11-27 hierarchy-aware search and Quick Find reveal
Existing dock search accepts multiword terms, source and filter names/type IDs and friendly names, scope/type/all-tab filters and match count; explicit facets keep matching rows/ancestors, free text retains matching subtrees. Versioned unscene_reveal_placement_v1 adapter validates main scene membership, every group/item ID and source UUID before expanding and selecting; no OBS activation. RED missing hierarchy predicate; GREEN 20/20 CTests. Native dual-plugin OBS 32.2.0 13/13 checks in Aftermarket tests/native/run-search-upgrade.sh: reveal while program unchanged, source hierarchy and filter match scope verified. Evidence /tmp/am-search-upgrade.pinoqX. Secondary canvas navigation and embedded nested-scene expansion not added; grouped and repeated exact selection not individually native-tested, other platforms unverified. Exact staged binary installed, backup /home/myrqyry/loam/unscene/build/search-upgrade-backup.fIUW2t. No production restart or push.

## 2026-11-27 full-width scene titles and hover overlays
Removed separate reserved scene chevron slot and persistent width of transient scene actions. Chevron replaces artwork in its existing footprint; hover buttons use header-local overlay geometry, title keeps stationary full idle bounds and fades beneath visible controls. Persistent live/status/note indicators remain readable. Paint-only bold title with up to 10% enlargement instead of 20%; sources/folders and row height policy unchanged. RED row test reproduced reserved width; GREEN 20/20 CTests covering full 324px title, artwork swap, stable geometry, overlay intersection and independent clicks. Native isolated OBS 32.2.0 screenshots at 324px show full Sight Diffusion Pipeline at rest and hover overlay; chevron collapse/reopen and More actions verified. Evidence build/header-overlay-smoke. Actual custom thumbnail mode, other themes/platforms and live output performance not separately verified. Exact staged binary installed atomically; backup /home/myrqyry/loam/unscene/build/header-overlay-backup.iNKxBX. No production restart or push.

## 2026-11-27 native linked asynchronous video
Implemented the first self-contained linked-source duplication path in Unscene (no third-party duplication runtime). Existing Copy source → destination scene More actions → Paste (linked asynchronous video); eligibility limited to public leaf async-video inputs, retains transform/crop/scale/blend/lock/visibility via ItemCopy, adds/reuses one upstream visible async-video tap, initially top of async chain; rollback newly added tap on failed placement. UUID-based source/tap identity, two owned frame slots, try-lock/latest/drop instead of unbounded queues, no callback fanout to branch output under producer lock, branch-only showing refs, stale timeout, no audio. Conservative format/4096x2160 limits. Native versioned create/can-link adapter exported for optional Aftermarket use; Aftermarket menu integration not yet implemented. RED missing header; GREEN 21/21 CTests with frame immutability and backpressure, shared tap and save/load identity. Native OBS 32.2.0 12/12 checks actual copy and paste menu, preserved placement and program, two live branches independently modifying frames (82 upstream, 70/69 branch frames, zero errors), rename, tap removal stops frames/releases input, clean exit, libobs zero reported leaks. First native UI run crashed at shutdown in third-party vertical-canvas.so (core 326748, backtrace /tmp/unscene-link-bt.log); a second fixture also selected that plugin's automatically added scene. Explicit named main-canvas fixture and isolated system-plugin directory via temporary bwrap bind (no host changes) passed /tmp/unscene-linked-video.TaVZf8. Earlier standalone adapter run /tmp/unscene-linked-video.NaYKkJ exited cleanly with 8/8 checks. Actual Vertical Canvas coexistence not qualified; no physical capture, high-resolution throughput, HDR, Windows/macOS benchmark or restart frame delivery verification. Audio branching, rendered clone, dependency navigation and Aftermarket clipboard UI still outstanding. Exact tested staged binary installed atomically; backup /home/myrqyry/loam/unscene/build/linked-video-backup.Q94qmi. No production restart or push.

## 2026-11-28 native preview selection and hover
Source row click selects the exact placement in OBS's current editing scene through libobs, recursively deselecting other items (native preview behavior); same row click deselects. Validated group path, item ID and UUID; inactive rows retain local-only selection, Studio Mode targets preview. Hover reuses validated native SourceTreeItem enter/leave events, with guarded widget reference and cleanup on row replacement, hide, scene/collection change and shutdown. No overlay renderer, scene activation, capture or private memory access. RED native probe reproduced absent selection. GREEN 21/21 CTests, isolated OBS 32.2.0 staged 11/11 native checks including native Sources selection, groups, inactive isolation, hidden Sources dock, Studio Mode, actual hover pixel change and restoration without altering selection. Inspected actual selected and hover screenshots, evidence /tmp/unscene-preview-selection.uW8MO3; copies in Pictures/OBS-Colorway-20261128-191025/images. Native hover depends on the host's matching SourceTreeItem widget; collapsed native groups or unsupported widget implementations may not show hover. No other platforms, third-party canvas coexistence or live streaming performance qualification. Exact staged module atomically installed, backup /home/myrqyry/loam/unscene/build/preview-selection-backup.cK41RV. No production restart or push.

## 2026-11-30 — Linked video input-loss hold
Added opt-in Hold last frame on input loss to existing linked async video
source; default preserves blank-on-loss and two-second stale timeout.
Retains OBS-owned last frame without allocating a new history or keeping a
disconnected input showing. Disabling hold during loss clears output;
hide/teardown always clear. Fresh timestamps resume delivery. RED native
OBS fixture verified old module lacks property and loses rendered image;
GREEN 21/21 CTests and 20/20 full isolated OBS32 native checks, including
actual rendered pixels before loss, during stall, on recovery and after
tap removal, release of showing refs and disabling hold. Both branches
still independently modify frames with zero fixture errors. First setup
attempt lacked required stock rtmp-services module and timed out; corrected
disposable stock module set, no host mutation. Final OBS exit 0, evidence
in /tmp/unscene-linked-video.sUQYK0/obs.log. No physical capture, HDR,
cross-platform, live install or push qualified.

## 2026-11-30 — Bidirectional native preview selection

Recovered the pending native-to-Unscene selection patch. Native placement
selection is read from the current editing scene, including nested groups
and Studio Mode preview; multiple native selections remain highlighted,
with one primary row for expanded controls. External selection follows the
scene tab and expands ancestors; local selection acknowledges its native
result without replaying disclosure changes. No scene activation added.
Build and 21/21 CTests passed. Exact staged OBS module passed 17/17 native
checks in isolated OBS 32.2.0, exit 0. Earlier native tests failed on hover
and group checks; corrected the probe to scroll the target into view before
cursor movement, and establish a closed, deselected group before clicking.
The final probe verified actual hover pixels (1716 changed), selection and
deselection, nested selection with hidden native dock, multi-selection,
and Studio Mode preview isolation. Used disposable stock plugin directory;
requested Colorway theme unavailable in the fixture, OBS used Yami.
Evidence /tmp/unscene-preview-selection.xxcjhE/obs.log.
No production install or push.

## 2026-11-30 — Optional Streaming Media source-row health

Reuse the existing Unscene dock refresh and compact status label for a
theme-ink exclamation marker with a plain-text, accessible diagnostic.
Only visible placements of active enabled Streaming Media/Audio sources,
fresh v1 observations (0–2000 ms) in clock_stalled, recovering or error.
No marker for unknown, stale, unverified live, missing proc or ordinary
sources. Sample once per UUID per refresh, capped at 128 candidates;
query outside scene enumeration, no new timer, row reconstruction or
source mutation. RED row-test missing detail API, GREEN 21/21 CTests.
Exact staged module with actual Streaming Media in isolated OBS 32.2.0
passed 6/6 native checks: error marker, hide clears, show restores,
stop clears and same row widget retained across stop. Input was rejected
locally, not a real network outage. Evidence /tmp/unscene-media-health.GJzf1p/obs.log.
No production install/push. Theme fixture fell back to stock Yami.

Combined final staged module also passed all 17 native preview-selection checks again, exit 0. Evidence /tmp/unscene-preview-selection.Rxj7By/obs.log.

Startup-stall telemetry compatibility: classify the additional v1 producer
phase startup_stalled as a visible source warning; keep freshness and
unknown/live/paused exclusions. RED missing classifier, GREEN 21/21 CTests.
Final staged module paired with actual Streaming Media module passed all
6 native media-health regression checks, exit 0. The new startup phase was
qualified by deterministic classification, not a native startup fault.
Evidence /tmp/unscene-media-health.4Rvj9E/obs.log.

- Aitum-inspired production canvases (2026-11-30, 4e72a66): gear menu
  opens native canvas manager; create frontend-owned secondary canvas with
  explicit dimensions, recursively clone composition and substitute exact
  public input UUIDs, retain shared inputs, transforms and independent
  nested scene layout, activate secondary scene only by explicit action.
  No output start or main-program mutation. Native libobs test exercises
  configured video, nested composition, substitutions, ownership, transform
  and visibility readback, rejection and explicit activation. GREEN
  22/22 CTests and production Linux build after lifecycle fix. Desktop
  dialog/persistence and live rendering need independent OBS qualification.
  Remaining: responsive anchors and live synchronization, reusable component
  instances, portable production templates with device remapping and
  dedicated preview alignment/spacing tools. This is a one-time clone,
  not a continuously synchronized layout.

- Production canvas fit/fill and restart persistence (f06873b): explicit
  uniform center mapping for flat compositions, pixel-preserving legacy
  default; groups/nested scenes rejected for fit/fill before mutation.
  Native RED caught OBS restoring canvas identity/flags and scene but not
  video mix, zero-size readback and lost apparent placement. Manager-owned
  canvas UUID, dimensions and explicit active scene stored in collection
  module data; restore only missing video mix and empty secondary channel.
  Native regression now 9/9 initial + 5/5 restart checks, both exit 0,
  actual OBS 32.2.0 with disposable collection. 22/22 CTests, module built;
  /tmp/unscene-canvas-native.LIVBKb/first.log and reopen.log. Two libobs
  leak allocations reported on each run, cause not isolated. Native
  evidence covers flat fit, not every layout or group; no live production
  install or push. Remaining: per-placement anchors and responsive groups,
  live clone synchronization, portable templates and previews.

- Canvas placement anchors and fixed-size nested components (59d422a):
  nine anchor positions per root scene-item ID with source UUID validation,
  uniform fit/fill, and independent local coordinates for nested scenes.
  New nested scenes preserve original dimensions and child transforms,
  including when the parent is scaled. Duplicate input placements tested
  separately. Groups still require Keep pixels; anchors apply at clone time,
  not continuously as the original changes. 22/22 CTests passed. Native
  OBS 32.2: 11 initial + 6 restart checks passed with stock system modules
  isolated via the existing bwrap pattern, exit 0 and zero reported libobs
  leaks on both runs. Evidence /tmp/unscene-canvas-native.9FwTTV.
  With additional installed third-party modules loaded, the earlier
  restart test passed its assertions but aborted on shutdown with heap
  corruption; exact interacting module not established. No live install
  or push. Existing concurrent documentation edits were not staged;
  update the production canvas usage section to reflect nested scenes,
  placement anchors and the remaining group limitation. Remaining:
  responsive group handling, live synchronization, portable templates
  and preview guides.

- Idle snapshot resource reuse (2026-12-03): one noncopyable dock-owned
  workspace, lazy render/staging creation, staging replacement on thumbnail
  geometry change, explicit reset at frontend stop, no source reference
  retention. Cached-only default and all four output gates unchanged.
  Native libobs/OpenGL regression verifies 31 same-size captures with one
  render wrapper and one staging surface, changing pixels, independent
  copied images, two aspect-ratio transitions, hidden-source rejection and
  idempotent reset/reacquisition (34 captures total, two render and four
  staging creations). Full local CTest 23/23 and staged legacy module +
  license layout passed. No live dock interaction or output-start race
  benchmark; synchronous readback remains opt-in and is not zero-contention.
  No install to active OBS or push. Existing untracked Python cache preserved.

- Source rename native Undo/Redo (2026-12-07, FP-08): shared source
  UUID, expected collection and old name checked both on dialog
  acceptance and undo/redo. Refuse name collisions and stale external
  renames; don't retain a source through the modal dialog. Original
  rename only registers undo after verified change. No scene activation
  or placement changes. RED actual OBS 32.2.0 lacked native undo/redo;
  GREEN isolated OBS source-tools probe 21/21 including shared
  placement identity, collision and stale-name guards, plus removal
  and Files view regression. Rebuilt full local suite 23/23. Evidence
  /tmp/unscene-rename-red2.log, /tmp/unscene-rename-final.log,
  /tmp/unscene-rename-full-test.log. Scene collection switch and
  deleted-source guards inspected but not independently exercised;
  no live install, cross-platform qualification or publication.

- Reference paste native Undo/Redo (2026-12-07, FP-08): use OBS
  scene-item save/add APIs for the newly pasted placement only,
  preserving its original ID, native state and shared input UUID.
  Retain no extra source references across history entries; validate
  original copied placement, destination sibling sequence, collection
  and exact input. Undo compares native placement state (ignores source
  rename); Redo requires the saved ID to be absent. Failed guards log
  and skip, but OBS may advance its stack. Conservative original-anchor
  requirement can skip even when another reference exists. No undo
  support added for removal, duplicate or linked paste, or Add source.
  RED native reference paste worked but Undo/Redo absent; GREEN
  isolated OBS 32.2.0 26/26, including preserved placement ID, position,
  crop, visibility, lock, scale filter, shared source and program scene,
  stale placement guard, original-anchor removal guard and prior tools.
  Full rebuilt CTest 23/23. Evidence /tmp/unscene-reference-{red2,final,full-test}.log.
  Collection/order collision guards not independently exercised, native
  placement hotkey rebinding not separately qualified. No install/push.

- Shared-source placement removal Undo/Redo (2026-12-07, FP-08):
  reuse reference-paste history registration and native scene-item
  serialization; capture original bottom-to-top layer position.
  Eligible direct items have another direct placement in a current
  ordinary scene and no show/hide transitions. Confirmation distinguishes
  supported recovery from unsupported removal; validate snapshot,
  sibling sequence and anchor again after confirmation. No source
  resurrection or retained history references. Last-placement,
  group-child and transition-bearing removal retain explicit no-undo
  warning. RED existing removal succeeded but native Undo/Redo absent;
  GREEN isolated OBS 32.2.0 29/29, including middle-layer restoration
  with original item ID, same shared source, position, visibility,
  lock, siblings and subsequent redo; last-placement warning and
  no new undo entry verified. Prior rename, reference-paste, file tools
  also passed. Full rebuilt CTest 23/23. Evidence
  /tmp/unscene-remove-{red,final,full-test}.log.
  Other canvas/group anchor discovery, transition-bearing removal,
  placement hotkey rebinding and post-dialog invalidation not separately
  qualified. No live installation or push.

## 2026-12-07 — Asynchronous Files thumbnails (Kodi-inspired)

- Reuse Unscene's existing CPU AssetWorker, no worker-framework copy or change. Visible supported still-image rows get 32 px previews from bounded 64 px QImages; two request slots, 256-entry session LRU, size/mtime recheck, priority for uncached/oldest visible rows. Cancel obsolete results on navigation, scrolling or hide. Native file icons remain fallback; no OBS graphics calls, disk cache or video decoder. In-flight filesystem operations are joined on destruction; disconnected/slow mounts can delay shutdown. Same-size and same-mtime replacements are not guaranteed detectable.
- RED existing module failed actual red thumbnail and blue replacement pixel checks; GREEN isolated OBS with Colorway 34/34 source-tools checks including those pixels, file drag/source insertion, narrow dock and unchanged Program. Screenshot inspected. 23/23 full CTests including bounded aspect-ratio decode, unchanged metadata, oversized and corrupt image regression in appearance test. OBS exited 0; two previously reported outstanding allocations remain undiagnosed. Evidence /tmp/unscene-file-thumbs-{red,green,unit}.log and /tmp/unscene-source-tools.c5kE4m/files.png. Active-stream performance and other platforms not qualified.
- Installed-layout qualification: CMake install removed the build RUNPATH as expected, both artifacts resolve the same libobs/Qt paths locally. Exact staged binary passed 32/34 native checks on two runs (both thumbnail pixel checks passed each time; early existing source-picker anchor/titleless Escape checks failed, no picker geometry was observed). Cause not established; no production swap or push. Retain staged artifact outside the plugin scan root and qualify the existing popup fixture/behavior before installation. Logs /tmp/unscene-file-thumbs-installed-{layout,rerun}.log.
- Follow-up qualification: unchanged staged binary passed with added diagnostics, then 34/34 twice with bounded real-pointer/visible-action and popup polling instead of single fixed-delay sampling. Both original anchor and titleless/Escape assertions retained; no production picker change. Exact intermittent trigger not proven, but fixture timing sensitivity established. Full 23/23 CTests passed. Logs /tmp/unscene-picker-{diag-stage,bounded-stage1,bounded-stage2,bounded-ctest}.log. Stage SHA-256 7212a2c82cbcfc960679496685ca9502e8e7cde2d7e21d8978a5dbfb496307ab.

## 2026-12-07 — Saved Files folders

- Kodi-inspired persistent local folder shortcuts via star menu and directory context menu; save current, jump, remove (including unavailable paths). Profile-local `file-shortcuts.ini`, normalized absolute paths, 64-entry cap, no probing saved paths at startup, no filesystem mutation. Menu rebuilt without retaining old submenu actions. Unavailable paths remain saved and navigate reports unavailability.
- RED missing API and three native checks failed on installed previous module. GREEN 23/23 CTests including store reload, normalization, duplicate, removal, unavailable-path persistence, limit. Exact CMake staged module passed 37/37 native Colorway source-tools checks, then 38/38 after menu cleanup including no stale open/remove actions and previous thumbnail/picker/source tools. OBS exit 0; existing outstanding allocations not diagnosed. Evidence /tmp/unscene-favorites-{red,unit-red,final-ctest,final-native}.log. Actual remount, cross-platform and restart of native GUI not separately exercised; persistence qualified by independent settings-store instances. No publication.

## 2026-12-04 — Native inspector minimum-width follow-up

Main run 47474877899: all four engine jobs and six plugin legs passed;
both Windows inspector tests failed at 279px minimum / 276px viewport.
Reproduced the underlying constraint at 250px dock width, 30px font on
Linux minimal (274px minimum / 224px viewport). Unbreakable label words
and the checkbox caption imposed the minimum even after pair reflow.
Wrap labels anywhere using the native style palette, separate the native
checkbox indicator from its wrapping clickable caption, retain accessible
names, original values and numeric reflow. Existing 300px test unchanged;
additional 250px and label-click regression passes minimal and offscreen.
Clean pinned OBS32 local build: 23/23 tests; pinned graphics/effects canvas
probe also passed. Hosted Windows confirmation still required. No main
merge; Aftermarket's vendored copy is separate and not changed here.

## 2026-12-11 — Shared multi-reader frame leases

FrameMailbox now adapts the starter's independently authored
GPL-2.0-or-later leased-mailbox.hpp at 9dd74602b6aac537ec6889e492248fa262c53a97.
Two slots, try-lock publication/read, blocking clear and drop while all
slots are reader-held are unchanged. OBS frame allocation/copy and
supported formats remain in Unscene. Readers must hold a strong lease
for every access; never retain a raw pointer or resurrect an expired
lease using weak_ptr. The native test exercises held BGRA plus a
different-sized NV12 frame, two readers, saturation, clear and
republication, and existing libobs source registration/save/restore.
Configured module and linked-video test rebuilt; all 23 configured
CTest cases passed (unrelated test executables not rebuilt). No live
dock/active-output qualification, install or push.

## 2026-12-11 — Shared Colorway plugin icon registry

Replaced the adapted duplicate registry with an exact snapshot of
Aftermarket 4bff6b88a189d152681645605d8b498248ac689e (GPL-3.0-or-later).
Source-specific versioned ID precedence, unversioned fallback, fixed
theme roots, palette modes and bounded DPI rendering preserved.
No new runtime dependency on Aftermarket or Colorway. Provenance in
src/shared-qt/origin.json; scripts/check-shared-qt.py verifies both
the committed source blob and digest (including negative drift fixture).
Module rebuilt; 23/23 configured CTests passed, then rebuilt theme test
with explicit versioned-ID and high-DPI pixel regression passed.
No full-color artwork, source picker interaction or native shape fallback
policy changed. No live install, push or new isolated OBS UI probe here.

## 2026-12-11 — Shared popup geometry

Pin Aftermarket's GPL-3.0-or-later popup-geometry.hpp at
211c29a268805b61cc9fe1a37c46ff372fb44837. Share logical-coordinate
size fitting, clamping and vertical-side choice; preserve Unscene's
larger-horizontal-space preference, clicked-row anchor, eight-pixel
margin and decorated-dialog insets. Module and source-picker test
rebuilt, 23/23 configured CTests passed (unrelated test executables
not rebuilt). New tests cover tiny/empty work areas and both sides
fitting. Isolated actual OBS with both rebuilt plugins passed all
6 picker thumbnail checks, program scene unchanged, exit 0. That
probe is not a multi-monitor test. Log retains unrelated host/third-party
shutdown diagnostics; not investigated here. No installation or push.

## 2026-12-11 — Shared elapsed-time animation budget

Pin Aftermarket fbed9980107a94afba716b2a581ac445815d5ddc
src/shared-qt/motion-budget.hpp (GPL-3.0-or-later). Reveal, InspectorDrawer
and ReorderLayout admit elapsed-time updates at a 16 ms budget, keeping
their existing duration/easing/settle policies. Ignore stopped-animation
configuration value changes; each new run resets its budget after
explicit start geometry is applied. Paint-only hover/glyph animations
remain unchanged. Rebuilt module and motion/row/theme/inspector targets;
23/23 configured tests passed (unrelated executables not rebuilt).
New reversal, 1 ms endpoint, existing Off and reorder tests passed.
Isolated actual OBS source tools 38/38, exit 0, including row-triggered
picker, source actions, browser, and program unchanged. This probe is
not an animation frame-rate benchmark. No live installation or push.
