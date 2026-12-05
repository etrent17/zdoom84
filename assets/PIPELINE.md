# Asset pipeline

Phase 7 content is authored outside the runtime and converted into small, static C assets. The conversion tools use only Python's standard library so they can run in CI and on a contributor's machine.

## 1. Create source content

Keep original content in the matching asset directory:

- maps: a human-editable source map accepted by `tools/lvlcomp.py`
- sprites and interface art: ASCII PPM (`P3`) images, up to 320×240 and 256 colors
- sounds: 8-bit or 16-bit PCM WAV, mono or stereo
- metadata: an entry in `assets/manifest.json`

Use a `source/` subdirectory for editable inputs. Never replace source art or audio with its generated output.

## 2. Assign a stable manifest ID

Choose an unused ID in the matching range from `assets/manifest.json`:

| Kind | ID range |
| --- | --- |
| Map | 0x0100–0x01FF |
| Sprite | 0x0200–0x02FF |
| Interface | 0x0300–0x03FF |
| Sound | 0x0400–0x04FF |

Remove `"reserved": true` when the content exists. A non-reserved asset must declare `source`, `generated`, and `generated_from`; the latter must exactly match `source`. Image entries must also declare `width`, `height`, and `palette_colors`.

## 3. Convert source assets

Generate headers into `src/assets/generated/`:

```sh
python3 tools/assets/convert_image.py assets/sprites/source/scout_idle.ppm \
  src/assets/generated/scout_idle.h --symbol scout_idle --transparent FF00FF

python3 tools/assets/convert_sound.py assets/sounds/source/menu_move.wav \
  src/assets/generated/menu_move.h --symbol menu_move --rate 8192
```

The image converter emits an indexed-pixel array and RGB565 palette. Palette index zero is transparent only when `--transparent` is supplied. The audio converter downmixes to unsigned 8-bit mono and resamples to the requested rate.

Compile generated headers through a small owner module rather than including them directly from unrelated gameplay code. Generated files are committed with their source inputs so release builds are reproducible.

## 4. Validate before committing

```sh
python3 tools/assets/validate_assets.py
python3 tools/assets/validate_assets.py --require-generated
```

The first command validates metadata, IDs, dimensions, palette limits, and source paths. The second additionally requires every generated path to exist. Run it after conversion and in CI.

## 5. Review checklist

- Source is original or has compatible, documented redistribution rights.
- Source, generated file, ID, and converter command are traceable.
- Images remain readable at 96×64 logical resolution.
- Generated data does not require runtime allocation.
- Asset changes retain deterministic gameplay and fit the calculator's memory/frame budget.
