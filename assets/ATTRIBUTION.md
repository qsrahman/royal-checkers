# Asset attribution

Every asset in this repository, its source, and its license.

| File | Source | License |
|---|---|---|
| `sounds/move.wav` | Synthesized by `tools/make_sounds.py` | CC0 1.0 |
| `sounds/capture.wav` | Synthesized by `tools/make_sounds.py` | CC0 1.0 |
| `sounds/promotion.wav` | Synthesized by `tools/make_sounds.py` | CC0 1.0 |
| `sounds/game_end.wav` | Synthesized by `tools/make_sounds.py` | CC0 1.0 |

| `icon/RoyalCheckers.icon`, `icon/Assets.car`, `icon/RoyalCheckers.icns` | Drawn by `tools/make_icon.py` (needs Pillow and Xcode's `actool`); the `.icon` is the source, the other two are compiled from it | CC0 1.0 |

The sounds are generated from sine waves and filtered noise, not recorded or taken from any
third-party library, so there is nothing to credit and no restriction on their use. They are
dedicated to the public domain under CC0 1.0 (<https://creativecommons.org/publicdomain/zero/1.0/>).
`python3 tools/make_sounds.py` regenerates them byte for byte.
The icon is drawn from basic shapes (a walnut tile, a checker corner, a red king) in the same way, with no third-party artwork. `python3 tools/make_icon.py` regenerates it.
