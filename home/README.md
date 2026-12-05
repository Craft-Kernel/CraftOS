# home

Your own files, to be built into the kernel and put in `/home/crafter` at boot. Put a file in
the matching folder here, add a line for it to `os/fs/files.S`, and rebuild:

```
HOME_FILE "images/photo.cimg", "home/images/photo.cimg"
```

The main README's "Your own files" section has the details. This README itself isn't built in.
