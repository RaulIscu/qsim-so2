#include "cli_parsing.h"



// Parses the command given to the CLI, storing the input files, the number of threads to use during the computation and optional flags
bool parse_cli(int argc, char *argv[], char **fqubits_path, char **fcirc_path, size_t *nthreads, int *verb)
{
  *fqubits_path = NULL;
  *fcirc_path = NULL;
  *nthreads = 0;
  *verb = 0;

  char opt;                                                      // Variable for saving the option parsed from the CLI
  bool has_q = false, has_c = false, has_t = false;              // Boolean flags for recognizing which options have been correctly parsed

  // Index and option array for handling long-form options
	int option_index = 0;                                 
	struct option long_options[] = {
		{"qubits",         required_argument, NULL, 'q'},
		{"matrix-circuit", required_argument, NULL, 'c'},
		{"threads",        required_argument, NULL, 't'},
    {"verbose",        no_argument,       NULL, 'v'},
    {"very-verbose",   no_argument,       NULL, 'V'},
		{0,                0,                 0,    0}
	};

	// Using getopt_long instead of getopt allows for long-form options other than single-character options
	// The colon (:) at the beginning of the option string allows getopt_long to return different values based on the type of error
	// encountered: it returns ':' if there is a missing option argument, and it returns '?' if the parsed option isn't included in the option string 
	// The loop iterates until getopt_long returns -1, meaning that the CLI options have terminated
	while ((opt = getopt_long(argc, argv, ":q:c:t:vV", long_options, &option_index)) != -1)
	{
		switch (opt)
		{
			case 'q':
				if (optarg[0] == '-')                                    // If the argument of the option starts with '-', getopt_long incorrectly parsed the next option as an argument
				{
					printf(ANSI_COLOR_RED "ERRORE: argomento mancante per l'opzione -q!\n" ANSI_COLOR_RESET);
          return false;
				}

				*fqubits_path = malloc(strlen(optarg) + 1);
				if (*fqubits_path == NULL)
				{
          printf(ANSI_COLOR_RED "ERRORE: allocazione di memoria per l'opzione -q non riuscita!\n" ANSI_COLOR_RESET);
					return false;
				}

				strcpy(*fqubits_path, optarg);
				
				has_q = true;
				break;

			case 'c':
				if (optarg[0] == '-')
				{
					printf(ANSI_COLOR_RED "ERRORE: argomento mancante per l'opzione -c!\n" ANSI_COLOR_RESET);
          return false;
				}
				
				*fcirc_path = malloc(strlen(optarg) + 1);
				if (*fcirc_path == NULL)
				{
          printf(ANSI_COLOR_RED "ERRORE: allocazione di memoria per l'opzione -c non riuscita!\n" ANSI_COLOR_RESET);
					return false;
				}

				strcpy(*fcirc_path, optarg);

				has_c = true;
				break;

			case 't':
				if (optarg[0] == '-')
				{
					printf(ANSI_COLOR_RED "ERRORE: argomento mancante o non valido per l'opzione -t!\n" ANSI_COLOR_RESET);
					return false;
				}

				int nthreads_temp = atoi(optarg);
				if (nthreads_temp <= 0)
				{
					printf(ANSI_COLOR_RED "ERRORE: numero di threads inserito non valido!\n" ANSI_COLOR_RESET);
					return false;
				}

				*nthreads = (size_t) nthreads_temp;

				has_t = true;
				break;

      case 'v':
        if (*verb < 1) *verb = 1;                                // If the user already specified -V, the verbosity will be higher than 1 and it won't decrease
        break;

      case 'V':
        *verb = 2;
        break;

			case '?':
				if (optopt != 0 && optopt != '-') printf(ANSI_COLOR_RED "ERRORE: opzione specificata \"-%c\" non valida!\n" ANSI_COLOR_RESET, optopt);
				else printf(ANSI_COLOR_RED "ERRORE: opzione specificata \"%s\" non valida!\n" ANSI_COLOR_RESET, argv[optind - 1]);
			
				return false;

			case ':':
				printf(ANSI_COLOR_RED "ERRORE: argomento mancante per l'opzione -%c!\n" ANSI_COLOR_RESET, optopt);
        return false;
		}
	}

	if (!has_q || !has_c || !has_t)
	{
		if (!has_q) printf(ANSI_COLOR_RED "ERRORE: non è stata inserita l'opzione -q!\n" ANSI_COLOR_RESET);
		if (!has_c) printf(ANSI_COLOR_RED "ERRORE: non è stata inserita l'opzione -c!\n" ANSI_COLOR_RESET);
    if (!has_t) printf(ANSI_COLOR_RED "ERRORE: non è stata inserita l'opzione -t!\n" ANSI_COLOR_RESET);

		printf(ANSI_COLOR_RED "Per la corretta esecuzione del programma, l'utente dovrà indicare:\n" ANSI_COLOR_RESET);
		printf(ANSI_COLOR_RED "1. Un file di testo contenente i dati sui qubits (mediante l'opzione -q)\n" ANSI_COLOR_RESET);
		printf(ANSI_COLOR_RED "2. Un file di testo contenente i dati sulle porte quantistiche e sul circuito da simulare (mediante l'opzione -c)\n" ANSI_COLOR_RESET);
		printf(ANSI_COLOR_RED "3. Il numero di threads da utilizzare per la computazione (mediante l'opzione -t)\n" ANSI_COLOR_RESET);
		printf(ANSI_COLOR_RED "Ad esempio: \"./main.o -q qubits.txt -c circ.txt -t 10\"\n" ANSI_COLOR_RESET);

		return false;
	}

  return true;
}