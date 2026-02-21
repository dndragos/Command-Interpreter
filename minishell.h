#ifndef MINISHELL_H
#define MINISHELL_H

#include <stddef.h>

int getUserName(char *out, size_t size);

int getDirectory(char *out, size_t size);

void print_error(const char *msg);

char* find_path(char *cmd);

void handlePipeline(char *input, int *lastValid);

void handleCat(char **args, int count, int *lastValid);
void handleCd(const char *arg, int *lastValid);
void handleLs(const char *arg, int *lastValid);

#endif