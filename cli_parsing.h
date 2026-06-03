#ifndef CLI_PARSING_H
#define CLI_PARSING_H

#include <getopt.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "colors_printf.h"

// Parses the command given to the CLI, storing the input files, the number of threads to use during the computation and optional flags
bool parse_cli(int argc, char *argv[], char **fqubits_path, char **fcirc_path, size_t *nthreads, int *verb);

#endif