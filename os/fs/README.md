# fs

The file system: everything lives on a RAM disk, so it all starts fresh each boot.

| File         | What it is |
| ------------ | --- |
| `fs.c`       | The RAM disk itself: folders, files, big files, live files, moving and deleting |
| `sysfiles.c` | The CraftOS folder layout, built at boot: `/bin`, `/etc`, `/home/crafter`, `/proc`, `/usr` and so on |
| `trash.c`    | Moving things into the Recycle Bin and back out |
| `assets.S`   | Builds the pictures and fonts in `assets/` into CraftOS |
| `files.S`    | Builds your own files in `home/` into your home folder; see the main README's "Your own files" |
