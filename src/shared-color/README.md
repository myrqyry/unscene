# Shared perceptual color math

The header is a byte-identical copy of the original dependency-free
color helper authored for our OBS starter at commit 9917973
(src/runtime/perceptual-color.hpp). It matches Colorway's generated
palette math at bdb6445. Keep updates explicit and review the native
theme regressions before refreshing this copy. No runtime dependency
on Colorway, Aftermarket or a sibling checkout is required.

The Qt adapter in scene-palette.hpp preserves Unscene's established
container/header/selection/ink policy and converts its radian hue
arguments to the shared helper's degrees. This is SDR encoded sRGB
math, not HDR or alpha-aware surface contrast.
