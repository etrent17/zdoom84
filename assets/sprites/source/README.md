# Sprite source provenance

The 8×8 scout, medkit, projectile, weapon, and impact pixel art in this directory was created for ZDoom84. It is original project content, contributed for use and redistribution in ZDoom84. Magenta (`FF00FF`) is the transparent color.

Regenerate each header with:

```sh
for name in scout_idle medkit projectile weapon impact; do
  python3 tools/assets/convert_image.py "assets/sprites/source/$name.ppm" "src/assets/generated/$name.h" --symbol "$name" --transparent FF00FF
done
```
