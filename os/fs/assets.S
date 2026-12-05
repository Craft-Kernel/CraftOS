# the pictures, fonts and pages built right into the kernel. each file is
# copied in byte for byte, with a label at its start and another at its
# end, and sysfiles.c turns them into read-only files on the ram disk. the
# pictures are .cimg files, made from pngs by tools/assets/img2cimg.py.

.section .rodata

.macro ASSET name, file
.global asset_\name
.global asset_\name\()_end
.balign 4
asset_\name:
    .incbin "\file"
asset_\name\()_end:
.endm

ASSET wallpaper, "assets/wallpapers/wallpaper.cimg"
ASSET craft_16, "assets/icons/craft/craft-16.cimg"
ASSET craft_32, "assets/icons/craft/craft-32.cimg"
ASSET craft_48, "assets/icons/craft/craft-48.cimg"

# the status icons: info, question, warning and fail, each at 16, 32, 40 and 48 px.
ASSET info_16, "assets/icons/status/info-16.cimg"
ASSET info_32, "assets/icons/status/info-32.cimg"
ASSET info_40, "assets/icons/status/info-40.cimg"
ASSET info_48, "assets/icons/status/info-48.cimg"
ASSET question_16, "assets/icons/status/question-16.cimg"
ASSET question_32, "assets/icons/status/question-32.cimg"
ASSET question_40, "assets/icons/status/question-40.cimg"
ASSET question_48, "assets/icons/status/question-48.cimg"
ASSET warning_16, "assets/icons/status/warning-16.cimg"
ASSET warning_32, "assets/icons/status/warning-32.cimg"
ASSET warning_40, "assets/icons/status/warning-40.cimg"
ASSET warning_48, "assets/icons/status/warning-48.cimg"
ASSET fail_16, "assets/icons/status/fail-16.cimg"
ASSET fail_32, "assets/icons/status/fail-32.cimg"
ASSET fail_40, "assets/icons/status/fail-40.cimg"
ASSET fail_48, "assets/icons/status/fail-48.cimg"

# the ui font, dejavu sans at 12 px, regular and bold (see tools/ and the readme).
ASSET sans_12, "assets/fonts/sans-12.cfnt"
ASSET sans_bold_12, "assets/fonts/sans-bold-12.cfnt"
# and a smaller 10 px one, for desktop icon names too long for the 12 px font.
ASSET sans_10, "assets/fonts/sans-10.cfnt"

# solitaire's cards: the 52 faces in one sheet, the backs and empty slots in another.
ASSET sol_cards, "assets/games/solitaire/sol-cards.cimg"
ASSET sol_extras, "assets/games/solitaire/sol-extras.cimg"

# tetris's blocks: blue, green, orange, red, the ghost outline and an empty cell, 16 px each.
ASSET tetris_blocks, "assets/games/tetris/tetris-blocks.cimg"

# snake's sprites: head, body, turn, tail, apple and the two field tiles, 28 px each.
ASSET snake_sprites, "assets/games/snake/snake-sprites.cimg"

# a bigger size, for snake's messages.
ASSET sans_20, "assets/fonts/sans-20.cfnt"
ASSET sans_bold_20, "assets/fonts/sans-bold-20.cfnt"

# the app icons, from the craftos app icons design: files, term, tasks, settings,
# calc, notes, photos, clock, mines, trash and paint at 16, 28, 32 and 48 px,
# plus the white start-button cube at 16 and 22 px.
ASSET app_files_16, "assets/icons/apps/app-files-16.cimg"
ASSET app_files_28, "assets/icons/apps/app-files-28.cimg"
ASSET app_files_32, "assets/icons/apps/app-files-32.cimg"
ASSET app_files_48, "assets/icons/apps/app-files-48.cimg"
ASSET app_term_16, "assets/icons/apps/app-term-16.cimg"
ASSET app_term_28, "assets/icons/apps/app-term-28.cimg"
ASSET app_term_32, "assets/icons/apps/app-term-32.cimg"
ASSET app_term_48, "assets/icons/apps/app-term-48.cimg"
ASSET app_tasks_16, "assets/icons/apps/app-tasks-16.cimg"
ASSET app_tasks_28, "assets/icons/apps/app-tasks-28.cimg"
ASSET app_tasks_32, "assets/icons/apps/app-tasks-32.cimg"
ASSET app_tasks_48, "assets/icons/apps/app-tasks-48.cimg"
ASSET app_settings_16, "assets/icons/apps/app-settings-16.cimg"
ASSET app_settings_28, "assets/icons/apps/app-settings-28.cimg"
ASSET app_settings_32, "assets/icons/apps/app-settings-32.cimg"
ASSET app_settings_48, "assets/icons/apps/app-settings-48.cimg"
ASSET app_calc_16, "assets/icons/apps/app-calc-16.cimg"
ASSET app_calc_28, "assets/icons/apps/app-calc-28.cimg"
ASSET app_calc_32, "assets/icons/apps/app-calc-32.cimg"
ASSET app_calc_48, "assets/icons/apps/app-calc-48.cimg"
ASSET app_notes_16, "assets/icons/apps/app-notes-16.cimg"
ASSET app_notes_28, "assets/icons/apps/app-notes-28.cimg"
ASSET app_notes_32, "assets/icons/apps/app-notes-32.cimg"
ASSET app_notes_48, "assets/icons/apps/app-notes-48.cimg"
ASSET app_photos_16, "assets/icons/apps/app-photos-16.cimg"
ASSET app_photos_28, "assets/icons/apps/app-photos-28.cimg"
ASSET app_photos_32, "assets/icons/apps/app-photos-32.cimg"
ASSET app_photos_48, "assets/icons/apps/app-photos-48.cimg"
ASSET app_clock_16, "assets/icons/apps/app-clock-16.cimg"
ASSET app_clock_28, "assets/icons/apps/app-clock-28.cimg"
ASSET app_clock_32, "assets/icons/apps/app-clock-32.cimg"
ASSET app_clock_48, "assets/icons/apps/app-clock-48.cimg"
ASSET app_mines_16, "assets/icons/apps/app-mines-16.cimg"
ASSET app_mines_28, "assets/icons/apps/app-mines-28.cimg"
ASSET app_mines_32, "assets/icons/apps/app-mines-32.cimg"
ASSET app_mines_48, "assets/icons/apps/app-mines-48.cimg"
ASSET app_trash_16, "assets/icons/apps/app-trash-16.cimg"
ASSET app_trash_28, "assets/icons/apps/app-trash-28.cimg"
ASSET app_trash_32, "assets/icons/apps/app-trash-32.cimg"
ASSET app_trash_48, "assets/icons/apps/app-trash-48.cimg"
ASSET app_paint_16, "assets/icons/apps/app-paint-16.cimg"
ASSET app_paint_28, "assets/icons/apps/app-paint-28.cimg"
ASSET app_paint_32, "assets/icons/apps/app-paint-32.cimg"
ASSET app_paint_48, "assets/icons/apps/app-paint-48.cimg"
ASSET app_solitaire_16, "assets/icons/apps/app-solitaire-16.cimg"
ASSET app_solitaire_28, "assets/icons/apps/app-solitaire-28.cimg"
ASSET app_solitaire_32, "assets/icons/apps/app-solitaire-32.cimg"
ASSET app_solitaire_48, "assets/icons/apps/app-solitaire-48.cimg"
ASSET app_tetris_16, "assets/icons/apps/app-tetris-16.cimg"
ASSET app_tetris_28, "assets/icons/apps/app-tetris-28.cimg"
ASSET app_tetris_32, "assets/icons/apps/app-tetris-32.cimg"
ASSET app_tetris_48, "assets/icons/apps/app-tetris-48.cimg"
ASSET app_snake_16, "assets/icons/apps/app-snake-16.cimg"
ASSET app_snake_28, "assets/icons/apps/app-snake-28.cimg"
ASSET app_snake_32, "assets/icons/apps/app-snake-32.cimg"
ASSET app_snake_48, "assets/icons/apps/app-snake-48.cimg"

# the original files icon, from before craft explorer got its own. folders
# still wear it on the desktop and in the start menu.
ASSET app_folder_16, "assets/icons/apps/app-folder-16.cimg"
ASSET app_folder_28, "assets/icons/apps/app-folder-28.cimg"
ASSET app_folder_32, "assets/icons/apps/app-folder-32.cimg"
ASSET app_folder_48, "assets/icons/apps/app-folder-48.cimg"
ASSET app_start_16, "assets/icons/apps/app-start-16.cimg"
ASSET app_start_22, "assets/icons/apps/app-start-22.cimg"

