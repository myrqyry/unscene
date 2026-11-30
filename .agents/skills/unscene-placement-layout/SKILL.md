---
name: unscene-placement-layout
description: Use when changing Unscene scene/source hierarchy, exact placement transforms, preset storage, group traversal, copy/paste, or responsive layout and transform animations. Not for Timeline cue scheduling or source-wide filters.
---

# Unscene placement and layout

1. Read AGENTS.md, docs/usage.md, src/inspector.hpp, src/inspector-motion.hpp and src/item-copy.hpp. Separate the source object, exact scene-item placement and containing scene/group. Never resolve a placement solely by source name. Keep the correct parent/selection identity across reorder, collection change and duplicate source use.
2. Reuse TransformState for capture/decode/apply and named presets. Validate complete serialized state before storing/applying. Preserve unrelated OBS fields, crop, bounds, lock and original state on invalid input; use obs_sceneitem_defer_update_begin/end for paired info/crop updates. Deferred updates are not cross-thread atomic.
3. Layout presets or morphing must define coordinate reference (canvas or group), scale/bounds/anchor policy and actual OBS rounding; do not silently reinterpret legacy presets. Use existing inspector motion and native Qt ownership. Timeline owns persistent cue scheduling; Unscene owns placement editing and hierarchy UX.
4. Extend tests/inspector-test.cpp, tests/item-state-test.cpp, tests/scene-folders-test.cpp and other relevant copy/navigation tests. Test duplicate placements, groups, locking, invalid decode, preservation, different canvas sizes and narrow dock layouts as applicable. Build and CTest using README.md; follow skills/unscene-verify/SKILL.md for isolated native load/UI proof.

Done: intended scene-item placement and layout remain consistent in real OBS; persisted state is valid and layout behavior is verified at relevant dock sizes. Do not claim responsive layouts or full preset morphs are already implemented.

For provenance and designed behavioral cases see SOURCES.md and EVALS.md.
