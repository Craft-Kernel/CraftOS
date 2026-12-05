# assets

The pictures and fonts built into CraftOS by `os/fs/assets.S`, which puts them on
the RAM disk at boot (mostly under `/usr/share`). Pictures are CraftOS's own `.cimg` format and
fonts are `.cfnt`; the original PNGs are in `../Craft Assets`.

| Folder | What's in it |
| --- | --- |
| `icons/apps/` | The app icons at 16, 28, 32 and 48 px, and the Start cube at 16 and 22 |
| `icons/status/` | The info, question, warning and fail icons at 16, 32, 40 and 48 px |
| `icons/craft/` | The Craft cube logo at 16, 32 and 48 px |
| `fonts/` | DejaVu Sans at 10 and 12 px, regular and bold, and 20 px (regular and bold) for Snake |
| `wallpapers/` | The desktop wallpaper |
| `games/solitaire/` | Solitaire's card sheets |
| `games/tetris/` | Tetris's block sheet |
| `games/snake/` | Snake's sprite sheet |

To change a picture, convert the new PNG with `tools/assets/img2cimg.py`, put it here, and
rebuild. A new file also needs a line in `os/fs/assets.S` and one in `os/fs/sysfiles.c`.
