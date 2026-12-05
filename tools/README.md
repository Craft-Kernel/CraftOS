# tools

Scripts that run on your computer (in WSL or Linux), not in CraftOS.

| Path | What it does |
| --- | --- |
| `assets/img2cimg.py` | Converts a PNG to `.cimg` (needs only Python); see [`assets/img2cimg.md`](assets/img2cimg.md) |
| `assets/make-solitaire-cards.sh` | Builds Solitaire's card sheets and icon from `../Craft Assets/solitaire` (needs ImageMagick) |

Run them from the project folder, like `python3 tools/assets/img2cimg.py in.png out.cimg --size 32x32`.
