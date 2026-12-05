# Calculator

The calculator, with its own fixed-point maths (the kernel doesn't use floating point). Shared names start with `calc_`.

| File        | What it is |
| ----------- | --- |
| `calc.h`    | What the calculator's files share |
| `calc.c`    | The window, the display, and what each key does |
| `numbers.c` | The fixed-point numbers: adding, multiplying, dividing, and turning them into text and back |
| `draw.c`    | Drawing the keypad and the LCD display |
| `input.c`   | The mouse and keyboard |
