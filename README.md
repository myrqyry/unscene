# Unscene

**Scenes and sources, unfolded.**

A native OBS Studio dock that brings your entire scene collection into one
expandable, theme-aware workspace. Organize and edit sources without constantly
switching scenes. No Aftermarket dependency.

> **0.1.0 public-preview candidate.** Developed and runtime-tested on Linux x86_64
> with OBS Studio 32.2.0 and Qt 6. CI targets OBS 32/33 on Linux,
> Windows and macOS; runtime qualification outside Linux OBS 32.2.0 is pending.

| Current organization and shortcuts (dark) | Earlier light-theme preview |
| :---: | :---: |
| ![Scene tabs, pinning, counts and ordering](docs/screenshots/scene-tabs.png) | ![Scene hierarchy, light theme](docs/screenshots/preview-light.png) |

## Features

- Separate Scenes and Files views: browse real directories and drives, then add an image, local video/audio, text or HTML file as a compatible installed source in a chosen scene. The file browser is read-only and displays asynchronous still-image thumbnails for visible rows and remembers saved folders. Expanded source controls include confirmed removal of the exact placement and wrap on narrow docks.

- **Scenes and sources in one dock:** expand independently of activation, search collapsed scenes and groups, and persist expansion and thumbnail density.
- **Scene organization:** reorderable presentation-only tabs/folders, drag-to-move, separate organization undo/redo, pinned scenes, all-tab search, scene counts and native scene creation/duplication.
- **Quick editing:** second-row in/out transition, transform and blending controls.
- **[Production canvases](docs/usage.md#production-canvases):** clone a scene
  layout onto a secondary OBS canvas without switching the main program.
- **Dynamic appearance:** Material-inspired tonal scene containers, custom colors,
  artwork and icons, dimmed hidden sources, and theme-aware live/hover controls.
  Scene tones use shared SDR perceptual gamut fitting to preserve hue and
  lightness where possible, with separate scene/source contrast policies.
  See [current qualification](ACTIVE_WORK.md) for Linux theme checks.
- **Source management:** add existing or new inputs, copy references or duplicates
  across scenes, rename, reorder with animated drag and edge scrolling, and
  access properties, filters and native context menus.
- **Inspector:** editable transform drafts with presets, shared filter-stack
  management and direct source usage counts; pin the current item or follow selection.
- **Portable transfers:** copy/import/export individual sources and filters or
  filter stacks as JSON. Existing sources are not overwritten.
- **Motion and safety:** Off/Fast/Smooth motion settings, native OBS undo for
  supported edits, and automatic thumbnails while OBS outputs are idle.

| Source shortcuts | Search across tabs |
| :---: | :---: |
| ![Transform, transitions and blending shortcuts](docs/screenshots/source-shortcuts.png) | ![Search results across scene tabs](docs/screenshots/all-tabs-search.png) |

[Transform inspector preview](docs/screenshots/preview-inspector.png) · [Compact light-theme inspector](docs/screenshots/inspector-light-compact.png) · [Filter toolbar](docs/screenshots/inspector-light-filters.png)

[Detailed usage and limitations](docs/usage.md) · [Build checks](https://github.com/myrqyry/unscene/actions)

## Build and install

Requires a C++17 compiler, CMake 3.21+, Qt 6 Widgets/Svg development
packages, and libobs plus obs-frontend-api development packages matching the
target OBS version. The locally runtime-tested target is OBS 32.2.0 on Linux.
Linux tests require Xvfb and xauth for isolated libobs startup.

The following commands use the OBS 32 Linux per-user install path:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
cmake --install build --prefix "$HOME/.config/obs-studio/plugins/unscene"
```

If CMake cannot locate the OBS SDK, pass
`-Dlibobs_DIR=/path/to/sdk/lib/cmake/libobs` and
`-Dobs-frontend-api_DIR=/path/to/sdk/lib/cmake/obs-frontend-api`.
Restart OBS and enable **Docks → Unscene**. You can leave the original docks open
or hide them yourself. To uninstall, close OBS and remove only the installed
Unscene plugin directory; appearance/navigation settings are separate.

The [CI workflow](.github/workflows/ci.yml) targets Linux x86-64,
Windows x64, and macOS Intel/Apple Silicon against pinned OBS 32.2.0 and
33.0.3 SDKs. The current workflow requires at least 23 Linux tests and 22 native tests on Windows/macOS before packaging.
At checkpoint `679028e`, [Actions run 48648167695, attempt 2](https://github.com/myrqyry/unscene/actions/runs/48648167695/attempts/2) passed all eight jobs. All nine corresponding archives were independently audited for static package integrity and source payload consistency. These results qualify that exact revision, not every later commit. See [CI details](docs/ci.md).

CI artifacts are preview/test packages, not automatically published releases.
The manually dispatched **Prepare release draft** workflow promotes the exact
qualified archives with versioned filenames, SHA-256 checksums and a
qualification report after explicit redistribution review. It creates a
draft pre-release only; publication remains a separate maintainer decision.
Published downloads will appear on the [Releases page](https://github.com/myrqyry/unscene/releases).
OBS 32 Linux retains the original archive layout: extract into the Unscene
plugin directory above. OBS 32 Windows has an enclosing unscene folder with
bin/64bit/unscene.dll. OBS 33 Linux/Windows use a plugin directory with the
module at its root. macOS artifacts contain an unscene.plugin bundle; ad-hoc
signing is not notarization. Match the artifact to the actual OBS version and
architecture; successful compilation does not establish native runtime support.

## Important limitations

- Some direct management actions (add, reference/duplicate paste, remove,
  rename, scene creation and duplication) do not have native undo. Native menus may fall back to Unscene's own
  menus if OBS's internal model cannot be matched safely.
- Portable JSON does not package external files or remap third-party source
  references. Import only trusted settings. Scene/group bundles and item
  show/hide transitions are not supported.
- Idle snapshot capture uses a dock-owned reusable render target
  and staging surface (at most 96 × 54 each) with fresh image copies.
  Capture remains synchronous and gated while outputs are active. A single
  temporary showing reference lets inactive scenes and sources render without
  switching Program. Cached-only mode disables capture. Native regressions
  check real scene/source pixels, showing-reference cleanup, reuse, changing
  pixels, aspect-ratio transitions and capture guards;
  23/23 local CTests and staged packaging passed. No streaming benchmark
  or claim of zero graphics contention. See [usage](docs/usage.md).
- Cross-parent source drag, full scene/group management and indirect nested scene
  usage traversal are not implemented. Scene removal remains native-only. Scene-out
  overrides apply only to Unscene activation in normal mode when the destination has
  no incoming override. This is not yet a complete native-dock replacement.

## Aftermarket interoperability
Private scene, source, placement and filter notes share Aftermarket’s UUID-keyed local note store. Unscene follows Aftermarket alternating-row colors by default, with independent scene/source overrides in Dock settings. Neither plugin is required to run the other.

Scene headers expand/collapse their source cards from any non-button area. Contiguous source bands retain the scene’s tonal color, notes and alternating-row preferences.

Expanded scene headers provide native Filters and Projector shortcuts. Visual sources expose Projector in their expanded second row. Projectors offer aspect-aware compact monitoring and large review windows, along with native windowed/fullscreen options.

The Add Source popup follows Aftermarket’s compact Add new / Add existing layout, supports type-filtered multi-selection and initial visibility, and can target inactive scenes without switching them. Pinned shared icon, popup geometry and motion helpers preserve independent operation; `src/shared-qt/origin.json` and `scripts/check-shared-qt.py` track their source and byte identity. Reveal, inspector and reorder geometry updates use a 16 ms elapsed-time budget, not a guaranteed frame rate.

Unscene includes a native **Paste (linked asynchronous video)** option for compatible inputs: share one video capture while giving each linked instance its own filters and placement. No third-party duplication plugin required. Video-only; see the user guide for supported formats and limits.
## License

GPL-3.0-or-later. See [LICENSE](LICENSE) and [attribution](NOTICE.md).
