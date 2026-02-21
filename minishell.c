#include "minishell.h"

#include <ncurses.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <pwd.h>
#include <errno.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <dirent.h>
#include <grp.h>
#include <time.h>

int getUserName(char *out, size_t size) {
    int pipefd[2];

    if (pipe(pipefd) == -1) {
        perror("pipe");
        return -1;
    }

    pid_t pid = fork();

    if (pid < 0) {
        close(pipefd[0]);
        close(pipefd[1]);
        return -1;
    }

    if (pid == 0) {
        dup2(pipefd[1], STDOUT_FILENO);
        close(pipefd[0]);
        close(pipefd[1]);
        execlp("whoami", "whoami", (char *)NULL);
        exit(1);
    }

    close(pipefd[1]);

    ssize_t n;
    size_t off = 0;

    while ((n = read(pipefd[0], out + off, size - 1 - off)) > 0) {
        off += (size_t)n;
    }

    close(pipefd[0]);
    waitpid(pid, NULL, 0);

    if (off == 0) return -1;

    out[off] = '\0';
    if (off > 0 && out[off - 1] == '\n') out[off - 1] = '\0';

    return 0;
}

int getDirectory(char *out, size_t size) {
    int pipefd[2];

    if (pipe(pipefd) == -1) return -1;

    pid_t pid = fork();

    if (pid < 0) {
        close(pipefd[0]);
        close(pipefd[1]);
        return -1;
    }

    if (pid == 0) {
        dup2(pipefd[1], STDOUT_FILENO);
        close(pipefd[0]);
        close(pipefd[1]);
        execlp("pwd", "pwd", (char *)NULL);
        exit(1);
    }

    close(pipefd[1]);

    ssize_t n;
    size_t off = 0;

    while ((n = read(pipefd[0], out + off, size - 1 - off)) > 0) {
        off += (size_t)n;
    }

    close(pipefd[0]);
    waitpid(pid, NULL, 0);

    if (off == 0) return -1;

    out[off] = '\0';
    if (off > 0 && out[off - 1] == '\n') out[off - 1] = '\0';

    return 0;
}

void print_error(const char *msg) {
    addch('\n');
    attron(COLOR_PAIR(2));
    printw("%s\n", msg);
    attroff(COLOR_PAIR(2));
    refresh();
}

char* find_path(char *cmd) {
    if (strchr(cmd, '/'))  {
        if (access(cmd, X_OK) == 0) return cmd;
        return NULL;
    }

    char *p_env = getenv("PATH");
    if (!p_env) return NULL;

    char *path = strdup(p_env);
    if (!path) return NULL;

    char *tok = strtok(path, ":");

    while (tok) {
        char full[4096];
        snprintf(full, sizeof(full), "%s/%s", tok, cmd);

        if (access(full, X_OK) == 0) {
            free(path);
            return strdup(full);
        }

        tok = strtok(NULL, ":");
    }

    free(path);
    return NULL;
}

static void set_nonblocking(int fd) {
    int fl = fcntl(fd, F_GETFL, 0);
    if (fl >= 0) (void)fcntl(fd, F_SETFL, fl | O_NONBLOCK);
}

void handlePipeline(char *input, int *lastValid) {
    char *cmds[16];
    int n = 0;
    char buf[4096];

    strcpy(buf, input);

    char *t = strtok(buf, "|");
    while (t != NULL && n < 16) {
        cmds[n++] = t;
        t = strtok(NULL, "|");
    }

    if (n == 1) {
        char *args[64];
        int ac = 0;

        char *a = strtok(cmds[0], " ");
        while (a != NULL && ac < 63) {
            args[ac++] = a;
            a = strtok(NULL, " ");
        }
        args[ac] = NULL;

        if (ac == 0) {
            *lastValid = 0;
            return;
        }

        char *p = find_path(args[0]);
        if (p == NULL) {
            char err[512];
            snprintf(err, sizeof(err), "%s: command not found", args[0]);
            print_error(err);
            *lastValid = 0;
            return;
        }

        int in_p[2];
        int out_p[2];

        if (pipe(in_p) == -1 || pipe(out_p) == -1) {
            print_error("pipe failed");
            if (p != args[0]) free(p);
            *lastValid = 0;
            return;
        }

        pid_t pid = fork();
        if (pid < 0) {
            print_error("fork failed");
            close(in_p[0]); close(in_p[1]);
            close(out_p[0]); close(out_p[1]);
            if (p != args[0]) free(p);
            *lastValid = 0;
            return;
        }

        if (pid == 0) {
            dup2(in_p[0], STDIN_FILENO);
            dup2(out_p[1], STDOUT_FILENO);
            dup2(out_p[1], STDERR_FILENO);

            close(in_p[0]); close(in_p[1]);
            close(out_p[0]); close(out_p[1]);

            execv(p, args);
            _exit(127);
        }

        close(in_p[0]);
        close(out_p[1]);

        set_nonblocking(out_p[0]);
        nodelay(stdscr, TRUE);

        int stdin_closed = 0;
        int done = 0;

        while (!done) {
            /* output */
            char out[4096];
            while (1) {
                ssize_t r = read(out_p[0], out, sizeof(out));
                if (r > 0) {
                    addnstr(out, (int)r);
                    refresh();
                } else break;
            }

            /* input -> copil */
            int ch = getch();
            if (ch != ERR && !stdin_closed) {
                if (ch == 4) { /* Ctrl+D */
                    close(in_p[1]);
                    stdin_closed = 1;
                } else if (ch == KEY_BACKSPACE || ch == 127 || ch == 8) {
                    char c = 127;
                    (void)write(in_p[1], &c, 1);
                    int y, x;
                    getyx(stdscr, y, x);
                    if (x > 0) {
                        move(y, x - 1);
                        delch();
                    }
                    refresh();
                } else if (ch == '\n' || ch == '\r') {
                    char c = '\n';
                    (void)write(in_p[1], &c, 1);
                    addch('\n');
                    refresh();
                } else if (ch >= 32 && ch <= 126) {
                    char c = (char)ch;
                    (void)write(in_p[1], &c, 1);
                    addch(ch);
                    refresh();
                }
            }

            int status;
            pid_t w = waitpid(pid, &status, WNOHANG);
            if (w > 0) {
                while (1) {
                    ssize_t r = read(out_p[0], out, sizeof(out));
                    if (r > 0) addnstr(out, (int)r);
                    else break;
                }
                refresh();

                *lastValid = (WIFEXITED(status) && WEXITSTATUS(status) == 0) ? 1 : 0;
                done = 1;
            }

            usleep(10000);
        }

        nodelay(stdscr, FALSE);

        if (!stdin_closed) close(in_p[1]);
        close(out_p[0]);

        if (p != args[0]) free(p);
        return;
    }

    int pipes[15][2];
    for (int i = 0; i < n - 1; i++) {
        (void)pipe(pipes[i]);
    }

    int out_p[2];
    (void)pipe(out_p);

    pid_t pids[16];

    for (int i = 0; i < n; i++) {
        pids[i] = fork();

        if (pids[i] == 0) {
            if (i > 0) dup2(pipes[i - 1][0], STDIN_FILENO);

            if (i == n - 1) {
                dup2(out_p[1], STDOUT_FILENO);
                dup2(out_p[1], STDERR_FILENO);
            } else {
                dup2(pipes[i][1], STDOUT_FILENO);
            }

            for (int j = 0; j < n - 1; j++) {
                close(pipes[j][0]);
                close(pipes[j][1]);
            }

            close(out_p[0]);
            close(out_p[1]);

            char *args[64];
            int ac = 0;

            char *a = strtok(cmds[i], " ");
            while (a != NULL && ac < 63) {
                args[ac++] = a;
                a = strtok(NULL, " ");
            }
            args[ac] = NULL;

            if (ac > 0) {
                char *p = find_path(args[0]);
                if (p != NULL) execv(p, args);
            }

            exit(1);
        }
    }

    for (int i = 0; i < n - 1; i++) {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }

    close(out_p[1]);

    char out[4096];
    int done = 0;

    while (!done) {
        ssize_t r = read(out_p[0], out, sizeof(out));
        if (r > 0) {
            addnstr(out, (int)r);
            refresh();
        }

        int status;
        if (waitpid(pids[n - 1], &status, WNOHANG) > 0) {
            while (1) {
                r = read(out_p[0], out, sizeof(out));
                if (r <= 0) break;
                addnstr(out, (int)r);
            }

            *lastValid = (WIFEXITED(status) && WEXITSTATUS(status) == 0) ? 1 : 0;
            done = 1;
        }

        usleep(10000);
    }

    close(out_p[0]);
}

void handleCat(char **args, int count, int *lastValid) {
    for (int i = 1; i < count; i++) {
        int fd = open(args[i], O_RDONLY);

        if (fd < 0) {
            char err[512];
            snprintf(err, sizeof(err), "cat %s: %s", args[i], strerror(errno));
            print_error(err);
            *lastValid = 0;
            return;
        }

        char b[8192];
        ssize_t n;

        while ((n = read(fd, b, sizeof(b))) > 0) {
            addnstr(b, (int)n);
        }

        close(fd);
    }

    *lastValid = 1;
    refresh();
}

void handleCd(const char *arg, int *lastValid) {
    if (!arg || strlen(arg) == 0) {
        print_error("cd: missing path");
        *lastValid = 0;
        return;
    }

    if (chdir(arg) != 0) {
        char b[512];
        snprintf(b, sizeof(b), "cd: %s: %s", arg, strerror(errno));
        print_error(b);
        *lastValid = 0;
        return;
    }

    *lastValid = 1;
}

void handleLs(const char *arg, int *lastValid) {
    const char *dn = (arg && strlen(arg) > 0) ? arg : ".";

    DIR *d = opendir(dn);
    if (!d) {
        char b[512];
        snprintf(b, sizeof(b), "ls: %s: %s", dn, strerror(errno));
        print_error(b);
        *lastValid = 0;
        return;
    }

    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        char fp[2048];
        snprintf(fp, sizeof(fp), "%s/%s", dn, e->d_name);

        struct stat st;
        if (lstat(fp, &st) != 0) continue;

        char p[11];
        p[0] = S_ISDIR(st.st_mode) ? 'd' : S_ISLNK(st.st_mode) ? 'l' : '-';
        p[1] = (st.st_mode & S_IRUSR) ? 'r' : '-';
        p[2] = (st.st_mode & S_IWUSR) ? 'w' : '-';
        p[3] = (st.st_mode & S_IXUSR) ? 'x' : '-';
        p[4] = (st.st_mode & S_IRGRP) ? 'r' : '-';
        p[5] = (st.st_mode & S_IWGRP) ? 'w' : '-';
        p[6] = (st.st_mode & S_IXGRP) ? 'x' : '-';
        p[7] = (st.st_mode & S_IROTH) ? 'r' : '-';
        p[8] = (st.st_mode & S_IWOTH) ? 'w' : '-';
        p[9] = (st.st_mode & S_IXOTH) ? 'x' : '-';
        p[10] = '\0';

        struct passwd *pw = getpwuid(st.st_uid);
        struct group *gr = getgrgid(st.st_gid);

        char tb[64];
        strftime(tb, 64, "%b %d %H:%M", localtime(&st.st_mtime));

        printw("%s %4ld %-8s %-8s %8ld %s %s\n",
               p, (long)st.st_nlink,
               pw ? pw->pw_name : "?",
               gr ? gr->gr_name : "?",
               (long)st.st_size, tb, e->d_name);
    }

    closedir(d);
    *lastValid = 1;
    refresh();
}