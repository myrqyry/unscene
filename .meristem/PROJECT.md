# Unscene

Standalone native OBS combined scene/source dock. Independent expand, activate and source selection; hover actions and second-row tools; cached thumbnails, no forced activation. Theme-aware and no dependency on Aftermarket.

## Purpose

Unscene is a native OBS Studio dock that brings the entire scene collection into one expandable, theme-aware workspace. It organizes and edits sources without constantly switching scenes. No Aftermarket dependency.

## Stable invariants

- OBS owns the scene collection. Unscene does not maintain a second scene model on disk; editing actions mutate OBS state directly and can affect the live output. Presentation-only scene tabs are top-level folders, not native OBS collection switches. Folders store UUID membership and hierarchy in module settings; deletion promotes contents without deleting OBS scenes. Tab order and scene/folder membership can be edited by drag and drop; a bounded session-local organization history is independent of OBS edit undo.
- Production canvases are OBS-owned secondary canvases, separate from scene tabs. Unscene saves dimensions and the selected scene UUID for canvases it creates in OBS collection data. Cloning is a one-time operation that preserves shared inputs unless substituted; creating a canvas or cloning does not activate a scene or start an output. See the [production canvas guide](../docs/usage.md#production-canvases).
- Expanding a scene or selecting a source in the dock does not activate a scene. Explicit scene activation selects the program scene in normal mode or the preview scene in Studio Mode.
- Automatic snapshots default to idle-only capture; an explicitly saved cached-only preference is respected. One visible uncached source may receive a bounded auxiliary showing reference, never a Program/Preview switch. Capture is gated during output startup and while OBS reports streaming, recording, replay buffer, or virtual camera active.
- Sources are identified by UUID; item-targeted edits also identify the owning scene or group and the scene item ID. Duplicate paste and portable source import intentionally create independent OBS sources.

## Architecture and ownership boundaries

- **C++/CMake native plugin** with a verified local OBS 32.2.0 Linux x86_64 baseline; expanded CI targets OBS 32.2.0/33.0.3 on Linux, Windows and macOS (qualification pending). Qt 6 widgets. libobs + libobs-frontend-api.
- **Plugin**: `unscene.so` on Linux, `unscene.dll` on Windows, `unscene.plugin` bundle on macOS. CMake target: `unscene`.
- **Core modules**: scene hierarchy, scene/source selection, thumbnail cache, navigation/search, appearance/theme, source management (add/remove/copy/rename/reorder), drag scroll, motion system, inspector (transform/filters/usage), portable transfers (filter stack / single-source JSON), native OBS context menus.
- **CI**: The [pinned shared workflow](../.github/workflows/ci.yml) uses the [repository's CI driver](../.github/scripts/ci-verify.sh) for the full eight-job matrix. The pinned shared engine owns SDK preparation, native renderer/Qt test setup, named CTest receipts, and Windows/macOS package staging. The caller declares native test, notice and archive layout requirements. Shared CI builds, stages, packages and verifies Linux too, preserving the established flat legacy archive and source policy. The workflow sets the test floors. See [CI details](../docs/ci.md) for qualification and packaging status.
- **Testing**: [CMake](../CMakeLists.txt) registers the CTest suite. Use isolated OBS profiles for runtime verification.

## Known-good workflows

| Area | Authority |
|---|---|
| Build, test, install | [README](../README.md#build-and-install) and [CMake](../CMakeLists.txt) |
| Project identity, architecture, invariants | `.meristem/PROJECT.md` (this file) |
| Dated work and verification history | [`ACTIVE_WORK.md`](../ACTIVE_WORK.md); use Git for current branch and working-tree state |
| Agent rules | `AGENTS.md` (Meristem block) |
| Project decisions | `.meristem/DECISIONS.md` |
| Reusable lessons | `.meristem/LEARNINGS.md` |
| Known failures | `.meristem/ERRORS.md` |
| Requested capabilities | `.meristem/FEATURE_REQUESTS.md` |

## Verification expectations

- **C++**: Follow the README's configure, build, and CTest commands; report the result for the current tree.
- **Runtime**: Use a disposable OBS 32.2.0 profile to check Docks → Unscene and exercise affected behavior. Check collection edits in OBS collection data and dock preferences in Unscene's module configuration.
- **Install**: Use a temporary install prefix for verification. Preview packaging and publication are separate.
- **Snapshot policy**: Verify the default and output gates against [Graphics isolation](../docs/usage.md#graphics-isolation).

## Durable structural uncertainty

- Live OBS runtime testing is done in disposable profiles; stream performance benchmark and multi-thread graphics contention not independently measured.
- Native OBS Undo covers a growing subset of operations (filter add/remove/toggle/reorder/rename, source rename, reference paste, guarded shared-source placement removal, item reorder, visibility, lock, scale, blending, transform reset); direct scene/item add and last-reference, group-child or transition-bearing removal still lack native undo.
- Native OBS context menus delegate to OBS's Qt slots when safe; fallback to Unscene's own menus for inactive/unresolvable targets; exact native menu mapping is runtime-discovered.
- Portable JSON supports individual sources, single filters, and filter stacks; it is separate from the collection-scoped reference/duplicate clipboard. See the [usage guide](../docs/usage.md) for transfer limits.
- Theme-based tonal surfaces use local OKLab roles and preserve native selection colors. Historical captures cover light and dark OBS themes; they do not establish that switching themes live was exercised.
- Qt widget animation runs on GUI thread (asynchronous); frame-time impact during streaming not independently benchmarked.
- ReorderMotion caps at ≤96 visible rows and ≤32 moving widgets; large-batch restructures settle directly.
