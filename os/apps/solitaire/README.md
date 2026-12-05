# Solitaire

Klondike, with the cards from the CraftOS Solitaire design (`assets/games/solitaire`). Shared names start with `sol_`.

| File          | What it is |
| ------------- | --- |
| `solitaire.h` | What Solitaire's files share |
| `solitaire.c` | The window, the table, dealing, undo, and the rules for what can go where |
| `cards.c`     | Cutting up the card sheets, where every pile and card sits, and drawing it all |
| `menus.c`     | The Game and Help menus |
| `cascade.c`   | The bouncing-card show when you win |
| `input.c`     | Clicking, dragging and dropping cards, the keys, and the clock |
