#include <ncurses.h>
#include <string.h>
#include <stdio.h>

#include "minishell.h"

int main(void) {
    char input[4096];
    char uName[256], cDir[1024];
    int lastValid = 1;

    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    start_color();
    use_default_colors();
    init_pair(1, COLOR_CYAN, -1);
    init_pair(2, COLOR_RED, -1);
    bkgd(COLOR_PAIR(1));
    scrollok(stdscr, TRUE);

    (void)getUserName(uName, sizeof(uName));

    const char *art =
    "        __________\n"
    "       /          \\                                             (\n"
    "      /____________\\                                           (\\)\n"
    "       |:_:_:_:_:_|                                             ))\n"
    "       |_:_,--.:_:|                                          (\\\\//   )\n"
    "       |:_:|__|_:_|                         _               ) ))   ((\n"
    "    _  |_   _  :_:|   _   _   _            (_)             ((((   /)\\`\n"
    "   | |_| |_| |   _|  | |_| |_| |             o              \\\\)) (( (\n"
    "    \\_:_:_:_:/|_|_|_|\\:_:_:_:_/             .                ((   ))))\n"
    "     |_,-._:_:_:_:_:_:_:_.-,_|                                )) ((//\n"
    "     |:|_|:_:_:,---,:_:_:|_|:|                               ,-.  )/\n"
    "     |_:_:_:_,'     `,_:_:_:_|           _  o               ,;'))((\n"
    "     |:_:_:_/  _ | _  \\_:_:_:|          (_O                   ((  ))\n"
    "_____|_:_:_|  (o)-(o)  |_:_:_|--'`-.     ,--.                (((\\'/\n"
    " ', ;|:_:_:| -( .-. )- |:_:_:| ', ; `--._\\  /,---.~           \\`))\n"
    ".  ` |_:_:_|   \\`-'/   |_:_:_|.  ` .  `  /()\\.__( ) .,-----'`-\\((\n"
    " ', ;|:_:_:|    `-'    |:_:_:| ', ; ', ; `--'|   \\ ', ; ', ; ',')).,--\n"
    ".  `  .  ` .  ` .  ` .  ` .  ` .  ` .  ` .    .  ` .  ` .  ` .  ` .  `\n"
    " ', ; ', ; ', ; ', ; ', ; ', ; ', ; ', ; ', ; ', ; ', ; ', ; ', ; ', ;\n\n\n";

    addstr(art);
    refresh();

    while (1) {
        (void)getDirectory(cDir, sizeof(cDir));

        char pr[1300];
        snprintf(pr, sizeof(pr), "%s@%s %s : ", uName, cDir, lastValid ? "^_^" : "^o^");

        int y, x;
        getyx(stdscr, y, x);
        (void)x;

        move((y < LINES - 1) ? y : LINES - 1, 0);
        clrtoeol();
        attron(A_BOLD);
        addnstr(pr, COLS - 1);
        attroff(A_BOLD);
        refresh();

        int pos = 0;
        memset(input, 0, sizeof(input));

        int ch;
        while ((ch = getch()) != '\n') {
            if (ch == KEY_BACKSPACE || ch == 127 || ch == 8) {
                if (pos > 0) {
                    pos--;
                    input[pos] = '\0';
                    printw("\b \b");
                }
            } else if (ch >= 32 && ch <= 126 && pos < (int)sizeof(input) - 1) {
                input[pos++] = (char)ch;
                addch(ch);
            }
            refresh();
        }

        addch('\n');

        if (strcmp(input, "exit") == 0) break;
        if (input[0] == '\0') continue;

        if (strchr(input, '|') != NULL) {
            handlePipeline(input, &lastValid);
        } else if (strncmp(input, "cd", 2) == 0) {
            handleCd(strlen(input) > 3 ? input + 3 : NULL, &lastValid);
        } else if (strncmp(input, "cat", 3) == 0) {
            char *args[256];
            int ac = 0;
            char tmp[4096];

            strcpy(tmp, input);
            char *t = strtok(tmp, " ");
            while (t && ac < 255) {
                args[ac++] = t;
                t = strtok(NULL, " ");
            }

            handleCat(args, ac, &lastValid);
        } else if (strncmp(input, "ls", 2) == 0) {
            handleLs(strlen(input) > 3 ? input + 3 : NULL, &lastValid);
        } else {
            handlePipeline(input, &lastValid);
        }
    }

    endwin();
    return 0;
}