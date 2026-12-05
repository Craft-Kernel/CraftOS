# your own files, built into the kernel and put in your home folder at boot.
# drop a file into the matching folder under home/ next to the makefile
# (home/images, home/videos, home/music, home/documents or home/downloads),
# then add a line for it below, like this:
#
#     HOME_FILE "music/song.mp3", "home/music/song.mp3"
#
# the first part is where it goes inside /home/crafter, and the second is
# where the file really is. names on the ram disk can be up to 23
# characters long. the files show up in craft explorer like any others,
# and you can move, rename or delete them, but not change what's inside.
# everything listed here makes the kernel that much bigger, so keep an eye
# on really big videos.

.macro HOME_FILE path, file
    .pushsection .rodata
    .balign 4
.Lfile_\@:
    .incbin "\file"
.Lfile_end_\@:
.Lname_\@:
    .asciz "\path"
    .popsection
    .long .Lname_\@, .Lfile_\@, .Lfile_end_\@
.endm

# sysfiles.c walks this table: a name, and where its bytes start and end,
# for every file.
.section .rodata.home_files, "a"
.balign 4
.global home_files
.global home_files_end
home_files:

# ---- images ----
HOME_FILE "images/craft-explorer.cimg", "home/images/craft-explorer.cimg"

# ---- videos ----

# ---- music ----

# ---- documents ----

# ---- downloads ----

home_files_end:
