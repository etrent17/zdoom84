# Sprite source provenance

The 8×8 scout, medkit, projectile, weapon, and impact pixel art in this directory was created for ZDoom84. It is original project content, contributed for use and redistribution in ZDoom84. Magenta (`FF00FF`) is the transparent color.

Regenerate each header with:

```sh
for name in scout_idle medkit projectile weapon impact; do
  python3 tools/assets/convert_image.py "assets/sprites/source/$name.ppm" "src/assets/generated/$name.h" --symbol "$name" --transparent FF00FF
done
```

## Runtime use

Generated headers are owned by `src/renderer/sprites.c`. Enemy, pickup, and
projectile assets are used by the world renderer; weapon and impact assets are
registered for later interface/effect integration. Index zero is transparent.
The world renderer currently draws opaque pixels in its existing object colors;
the generated RGB565 palettes are retained for a future shared color palette.

Animation metadata uses static direction sequences and fixed-duration frames.
Frame selection is integer-only, loops, and supports horizontal mirroring. The
current art has one frame per asset. The raycaster uses the caller's persistent
`raycaster_stats.frame` as its frame tick; with a null stats pointer it uses
tick zero. Actual animation requires additional frames and a persistent counter.
