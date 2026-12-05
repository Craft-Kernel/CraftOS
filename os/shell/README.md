# shell

The CraftOS shell, used by both the text-mode console and the Terminal app. Typing `help`
lists every command.

| File         | What it is |
| ------------ | --- |
| `commands.h` | What the command files share |
| `shell.c`    | The current folder, the prompt, the table of every command, and running a line |
| `history.c`  | The command history in `/home/crafter/cmd-history`, and the up and down keys |
| `files.c`    | Files and folders: `ls`, `cd`, `pwd`, `cat`, `echo`, `mkdir`, `touch`, `rm`, `mv` and more |
| `desktop.c`  | Opening desktop apps: `edit`, `files`, `view`, `paint`, `mines`, `solitaire`, `tetris`, `snake`, `calc`, `taskman`, `ui` and `exit` |
| `tasks.c`    | Tasks: `ps`, `kill`, `pause`, `resume` and `sleep` |
| `system.c`   | The system: `clear`, `uname`, `whoami`, `hostname`, `date`, `uptime`, `free`, `reboot`, `shutdown` and more |
| `network.c`  | The network: `ifconfig`, `dhcp`, `ping`, `host`, `wget` and more |

To add a command, write a `cmd_` function in the file it fits and add a line for it to the
table in `shell.c`.
