#include <time.h>
#include "cli_parsing.h"
#include "file_parsing.h"
#include "matrix_mult.h"
#include "prob_measure.h" 

int main(int argc, char *argv[])
{
	printf(ANSI_COLOR_GREEN "---------- PROGETTO SO2 (GIUGNO 2026) ----------\n" ANSI_COLOR_RESET);
	printf(ANSI_COLOR_GREEN "------ Simulatore di circuiti quantistici ------\n\n" ANSI_COLOR_RESET);

	clock_t begin, end;                                            // Variables used to measure the time spent on each task by the program


	// CLI PARSING ------------------------------------------------------------------------------------------------------------------------------------


	char *fqubits_path;                                            // Path to the file containing the qubits data
	char *fcirc_path;                                              // Path to the file containing the quantum gates and circuit data
	size_t nthreads;                                               // Number of threads to use for the computation
	int verb;                                                      // Verbosity of the program output (0 = standard, 1 = verbose, 2 = very verbose)

	printf(ANSI_COLOR_YELLOW "Inizio il parsing della CLI...\n" ANSI_COLOR_RESET);

	begin = clock();

	if (!parse_cli(argc, argv, &fqubits_path, &fcirc_path, &nthreads, &verb))
	{
		free(fqubits_path);
		free(fcirc_path);
		return 1;
	}

	end = clock();

	printf(ANSI_COLOR_GREEN "Parsing della CLI effettuato con successo!\n" ANSI_COLOR_RESET);
	printf(ANSI_COLOR_GREEN "Tempo impiegato: %lfs\n\n" ANSI_COLOR_RESET, (double) (end - begin) / CLOCKS_PER_SEC);

	printf("FILE DEI QUBITS:   " ANSI_COLOR_CYAN "%s\n" ANSI_COLOR_RESET, fqubits_path);
	printf("FILE DEL CIRCUITO: " ANSI_COLOR_CYAN "%s\n" ANSI_COLOR_RESET, fcirc_path);
	printf("NUMERO DI THREADS: " ANSI_COLOR_CYAN "%ld\n" ANSI_COLOR_RESET, nthreads);
	printf("\n-------------------------------------------------\n\n");


	// QUBITS FILE PARSING ----------------------------------------------------------------------------------------------------------------------------


	printf(ANSI_COLOR_YELLOW "Inizio il parsing del file dei qubits...\n" ANSI_COLOR_RESET);

	begin = clock();

	FILE *fqubits = fopen(fqubits_path, "r");
	if (fqubits == NULL)
	{
		printf(ANSI_COLOR_RED "ERRORE: impossibile aprire il file specificato con l'opzione -q!\n" ANSI_COLOR_RESET);
		free(fqubits_path);
		free(fcirc_path);
		return 1;
	}

	free(fqubits_path);

	size_t nqubits;
	if (!parse_nqubits(fqubits, &nqubits))
	{
		free(fcirc_path);
		fclose(fqubits);
		return 1;
	}

	size_t qubits_init_dim = pow(2, nqubits);
	double complex *qubits_init = malloc(qubits_init_dim * sizeof(double complex));
	if (qubits_init != NULL)
	{
		if (!parse_initialstates(fqubits, qubits_init_dim, qubits_init))
		{
			free(qubits_init);
			free(fcirc_path);
			fclose(fqubits);
			return 1;
		}
	}
	else
	{
		printf(ANSI_COLOR_RED "ERRORE: allocazione di memoria per il vettore degli stati iniziali dei qubits non riuscita!\n" ANSI_COLOR_RESET);

		free(qubits_init);
		free(fcirc_path);
		fclose(fqubits);
		return 1;
	}

	fclose(fqubits);

	end = clock();

	printf(ANSI_COLOR_GREEN "Parsing dei file dei qubits effettuato con successo!\n" ANSI_COLOR_RESET);
	printf(ANSI_COLOR_GREEN "Tempo impiegato: %lfs\n\n" ANSI_COLOR_RESET, (double) (end - begin) / CLOCKS_PER_SEC);

	printf("Il circuito opererà su " ANSI_COLOR_CYAN "%ld qubits.\n" ANSI_COLOR_RESET , nqubits);
	
	if (verb == 2)
	{
		printf("Lo stato iniziale dei qubits è il seguente:\n");

		for (size_t i = 0; i < qubits_init_dim; i++)
		{
			if (creal(qubits_init[i]) < 0) printf(ANSI_COLOR_CYAN " %.5lf%+.5lfi " ANSI_COLOR_RESET, creal(qubits_init[i]), cimag(qubits_init[i]));
			else printf(ANSI_COLOR_CYAN " %.5lf%+.5lfi  " ANSI_COLOR_RESET, creal(qubits_init[i]), cimag(qubits_init[i]));

			if ((i + 1) % 8 == 0) printf("\n");                        // If it already printed 8 numbers on the same line, starts a new line
		}

		if (qubits_init_dim % 8 != 0) printf("\n");
	}

	printf("\n-------------------------------------------------\n\n");
	
	
	// QUANTUM GATE CIRCUIT FILE PARSING --------------------------------------------------------------------------------------------------------------
	
	
	printf(ANSI_COLOR_YELLOW "Inizio il parsing del file del circuito di porte quantistiche...\n" ANSI_COLOR_RESET);

	begin = clock();

	FILE *fcirc = fopen(fcirc_path, "r");
	if (fcirc == NULL)
	{
		printf("ERRORE: impossibile aprire il file specificato con l'opzione -c!\n");
		free(qubits_init);
		free(fcirc_path);
		return 1;
	}

	free(fcirc_path);

	size_t ngates;
	QGate_t *gates;
	if (!parse_gates(fcirc, qubits_init_dim, &ngates, &gates))
	{
		free(qubits_init);
		fclose(fcirc);
		return 1;
	}

	size_t circuit_dim;
	char **circuit;
	if (!parse_circuit(fcirc, gates, ngates, &circuit, &circuit_dim))
	{
		free(qubits_init);

		for (size_t i = 0; i < ngates; i++) 
    {
      free(gates[i].name);
      free(gates[i].matrix);
    }

		free(gates);
		
		fclose(fcirc);
		return 1;
	}

	size_t nmeasure;
	if (!parse_nmeasure(fcirc, &nmeasure))
	{
		free(qubits_init);

		for (size_t i = 0; i < ngates; i++) 
    {
      free(gates[i].name);
      free(gates[i].matrix);
    }

		free(gates);

		for (size_t i = 0; i < circuit_dim; i++) free(circuit[i]);
		free(circuit);

		fclose(fcirc);

		return 1;
	}

	fclose(fcirc);

	end = clock();

	printf(ANSI_COLOR_GREEN "Parsing dei file del circuito di porte quantistiche effettuato con successo!\n" ANSI_COLOR_RESET);
	printf(ANSI_COLOR_GREEN "Tempo impiegato: %lfs\n" ANSI_COLOR_RESET, (double) (end - begin) / CLOCKS_PER_SEC);

	if (verb >= 1)
	{
		printf("\nVengono definite " ANSI_COLOR_CYAN "%ld porte quantistiche" ANSI_COLOR_RESET ":\n", ngates);

		for (size_t i = 0; i < ngates; i++)
		{
			printf("- %ld° porta: " ANSI_COLOR_CYAN "%s" ANSI_COLOR_RESET " (compare " ANSI_COLOR_CYAN "%ld volte" ANSI_COLOR_RESET " nel circuito), dimensione: " ANSI_COLOR_CYAN "%ld\n" ANSI_COLOR_RESET, i + 1, gates[i].name, gates[i].uses, gates[i].dim);

			if (verb == 2)
			{
				if (qubits_init_dim > 8)
				{
					printf("Per via delle dimensioni elevate, la matrice complessa della porta %s non verrà stampata a schermo.\n", gates[i].name);
					printf("Verra' creato un file " ANSI_COLOR_CYAN "\"%s-gate.txt\"" ANSI_COLOR_RESET " nella directory corrente, contenente la matrice associata a tale porta...\n", gates[i].name);

					char filename[256];
					snprintf(filename, sizeof(filename), "%s-gate.txt", gates[i].name);        // Writes at most sizeof(filename) characters from the format string to filename 

					FILE *flog = fopen(filename, "w");                                         // Creates the file, accessing it in write mode
					if (flog == NULL)
					{
						printf(ANSI_COLOR_RED "ERRORE (NON FATALE): impossibile creare il file \"%s\"!\n" ANSI_COLOR_RESET, filename);
						continue;
					}

					fprintf(flog, "[(");

					for (size_t j = 0; j < gates[i].dim; j++)
					{
						if ((j + 1) % qubits_init_dim == 1 && j != 0) fprintf(flog, " (");     // If a new line has just been started, and it isn't the first line...

						if (creal(gates[i].matrix[j]) < 0) 
						{
							fprintf(flog, " %.5lf%+.5lfi", creal(gates[i].matrix[j]), cimag(gates[i].matrix[j]));

							if ((j + 1) % qubits_init_dim != 0) fprintf(flog, ",");
						}
						else 
						{
							fprintf(flog, " %.5lf%+.5lfi", creal(gates[i].matrix[j]), cimag(gates[i].matrix[j]));

							if ((j + 1) % qubits_init_dim != 0) fprintf(flog, ", ");
							else fprintf(flog, " ");
						}				

						if ((j + 1) % qubits_init_dim == 0 && (j + 1) != gates[i].dim) fprintf(flog, ")\n");         // If it reached the end of a line...
						if ((j + 1) == gates[i].dim) fprintf(flog, ")");                                             // If it reached the end of the matrix...
					}

					fprintf(flog, "]\n");

					fclose(flog);

					continue;
				} 

				printf("[(");

				for (size_t j = 0; j < gates[i].dim; j++)
				{
					if ((j + 1) % qubits_init_dim == 1 && j != 0) printf(" (");        // If a new line has just been started, and it isn't the first line...

					if (creal(gates[i].matrix[j]) < 0) 
					{
						printf(ANSI_COLOR_CYAN " %.5lf%+.5lfi" ANSI_COLOR_RESET, creal(gates[i].matrix[j]), cimag(gates[i].matrix[j]));

						if ((j + 1) % qubits_init_dim != 0) printf(",");
					}
					else 
					{
						printf(ANSI_COLOR_CYAN " %.5lf%+.5lfi" ANSI_COLOR_RESET, creal(gates[i].matrix[j]), cimag(gates[i].matrix[j]));

						if ((j + 1) % qubits_init_dim != 0) printf(", ");
						else printf(" ");
					}				

					if ((j + 1) % qubits_init_dim == 0 && (j + 1) != gates[i].dim) printf(")\n");        // If it reached the end of a line...
					if ((j + 1) == gates[i].dim) printf(")");                                            // If it reached the end of the matrix...
				}

				printf("]\n\n");
			}
		}

		printf("\nIl" ANSI_COLOR_CYAN " circuito " ANSI_COLOR_RESET "include " ANSI_COLOR_CYAN "%ld porte quantistiche" ANSI_COLOR_RESET ".\n", circuit_dim);
		for (size_t i = 0; i < circuit_dim; i++) printf("- %ld° porta del circuito: " ANSI_COLOR_CYAN "%s\n" ANSI_COLOR_RESET, i + 1, circuit[i]);

		if (nmeasure != 0) printf("\nLo stato finale del circuito verrà misurato " ANSI_COLOR_CYAN "%ld volte.\n" ANSI_COLOR_RESET, nmeasure);
	}
	
	printf("\n-------------------------------------------------\n\n");


	// UNITARY EVOLUTION ------------------------------------------------------------------------------------------------------------------------------

	
	printf(ANSI_COLOR_YELLOW "Inizio la fase di evoluzione unitaria del circuito quantistico...\n" ANSI_COLOR_RESET);
	if (verb >= 1) printf("\n");

	begin = clock();

	// The loop verifies that every quantum gate that has been previously defined is actually used in the circuit, and if it isn't then it frees the memory
	// allocated for it (since it won't be useful); after freeing the memory allocated for the eventually removed gate, the gate array is modified with memmove, 
	// in order to prevent empty holes in it 
	for (size_t i = 0; i < ngates; )                                         // Due to the eventual modification of the gate array, the counter isn't automatically incremented     
	{
		if (gates[i].uses == 0)
		{
			if (verb >= 1) 
			{
				printf("La porta %s non viene utilizzata all'interno del circuito, dunque verrà rimossa dalla memoria per ottimizzare l'esecuzione...\n", gates[i].name);
				if (i == ngates - 1) printf("\n");
			}

			free(gates[i].matrix);
			free(gates[i].name);

			gates[i].matrix = NULL;
			gates[i].name = NULL;

			size_t gates_to_move = ngates - i - 1;                               // The number of gates left to the right of the removed one, that will be shifted to the left
			if (gates_to_move > 0) memmove(&gates[i], &gates[i + 1], sizeof(QGate_t) * gates_to_move);

			ngates--;                                                            // The number of quantum gates has decreased by 1
		}
		else
		{
			i++;                                                                 // If no gate has been removed, we can increment the counter as usual
		}
	}

	if (ngates > 0) gates = realloc(gates, sizeof(QGate_t) * ngates);        // Reallocates the memory block for the gate array, avoiding memory leaks
	else                                                                     // If there are no more gates left, we can free the gate array itself as well
	{
		free(gates);
		gates = NULL;
	}

	double complex *v_in = qubits_init;                                                // Pointer to the current state of the quantum circuit (input of the matrix-vector multiplication)
	qubits_init = NULL;
	double complex *v_out = malloc(sizeof(double complex) * qubits_init_dim);          // Pointer to the "next" state of the quantum circuit (output of the matrix-vector multiplication)

	for (size_t i = 0; i < circuit_dim; i++)                                           // Loop that looks up the next quantum gate of the circuit 
	{
		int index = -1;

		for (size_t j = 0; j < ngates; j++)
    {
      if (gates[j].name != NULL && strcmp(circuit[i], gates[j].name) == 0)
      {
        index = j;
        break;
      }
    }

		if (verb >= 1) printf(ANSI_COLOR_YELLOW "Applicando la porta quantistica %s al vettore di stato del circuito...\n" ANSI_COLOR_RESET, gates[index].name);

		if (!matrixvector_mult_manager(gates[index].matrix, v_in, v_out, qubits_init_dim, nthreads))
		{
			for (size_t j = 0; j < ngates; j++) 
			{
				free(gates[j].name);
				free(gates[j].matrix);
			}

			free(gates);

			for (size_t j = 0; j < circuit_dim; j++) free(circuit[j]);
			free(circuit);

			free(v_in);
			free(v_out);

			return 1;
		}

		// Swapping v_in and v_out, since v_out will become the input for the next matrix-vector multiplication (hence, the new v_in) and the previous values
		// of v_in are now irrelevant, hence overwritable 
		double complex *temp = v_in;
		v_in = v_out;
		v_out = temp;

		if (verb >= 1)
		{
			printf(ANSI_COLOR_GREEN "Applicazione della porta quantistica %s effettuata con successo!\n\n" ANSI_COLOR_RESET, gates[index].name);

			if (verb == 2 && i != circuit_dim - 1)
			{
				printf("Stato parziale del circuito dopo l'applicazione della " ANSI_COLOR_CYAN "%ld° porta quantistica" ANSI_COLOR_RESET ":\n", i + 1);

				for (size_t j = 0; j < qubits_init_dim; j++)
				{
					if (creal(v_in[j]) < 0) printf(ANSI_COLOR_CYAN " %.5lf%+.5lfi " ANSI_COLOR_RESET, creal(v_in[j]), cimag(v_in[j]));
					else printf(ANSI_COLOR_CYAN " %.5lf%+.5lfi  " ANSI_COLOR_RESET, creal(v_in[j]), cimag(v_in[j]));

					if ((j + 1) % 8 == 0) printf("\n");                      // If it already printed 8 numbers on the same line, starts a new line
				}

				if (qubits_init_dim % 8 != 0) printf("\n");
				printf("\n");
			}
		}

		gates[index].uses--;                                         // After applying a quantum gate, its appearences in the circuit decrease by 1
		if (gates[index].uses == 0)                                  // If a quantum gate no longer appears in the circuit, it can be eliminated for optimization purposes
		{
			if (verb >= 1) {
				printf(ANSI_COLOR_YELLOW "La porta %s, da adesso in poi, non compare più nel circuito quantistico, dunque verrà rimossa dalla memoria...\n\n" ANSI_COLOR_RESET, gates[index].name);
			}

			free(gates[index].name);
			free(gates[index].matrix);

			gates[index].name = NULL;
			gates[index].matrix = NULL;
		}
	}

	end = clock();

	printf(ANSI_COLOR_GREEN "Evoluzione unitaria del circuito quantistico effettuata con successo!\n" ANSI_COLOR_RESET);
	printf(ANSI_COLOR_GREEN "Tempo impiegato: %lfs\n" ANSI_COLOR_RESET, (double) (end - begin) / CLOCKS_PER_SEC);

	printf("\nLo " ANSI_COLOR_CYAN "stato finale" ANSI_COLOR_RESET " del circuito è il seguente:\n");

	for (size_t i = 0; i < qubits_init_dim; i++)
	{
		if (creal(v_in[i]) < 0) printf(ANSI_COLOR_CYAN " %.5lf%+.5lfi " ANSI_COLOR_RESET, creal(v_in[i]), cimag(v_in[i]));
		else printf(ANSI_COLOR_CYAN " %.5lf%+.5lfi  " ANSI_COLOR_RESET, creal(v_in[i]), cimag(v_in[i]));

		if ((i + 1) % 8 == 0) printf("\n");                          // If it already printed 8 numbers on the same line, starts a new line
	}

	if (qubits_init_dim % 8 != 0) printf("\n");

	for (size_t i = 0; i < ngates; i++) 
	{
		free(gates[i].name);
		free(gates[i].matrix);
	}

	free(gates);

	for (size_t i = 0; i < circuit_dim; i++) free(circuit[i]);
	free(circuit);

	free(v_out);

	printf("\n-------------------------------------------------\n\n");


	// PROBABILISTIC MEASUREMENT OF OUTPUT VALUES -----------------------------------------------------------------------------------------------------


	if (nmeasure > 0)                                              // The measurements will only be computed if the user specified it
	{
		printf(ANSI_COLOR_YELLOW "Inizio la fase di misurazione probabilistica dei valori di uscita del circuito quantistico...\n" ANSI_COLOR_RESET);

		begin = clock();

		size_t *freqs = calloc(qubits_init_dim, sizeof(size_t));     // Array for the frequencies of the output values of the circuit
		if (freqs == NULL)
		{
			printf(ANSI_COLOR_RED "ERRORE: allocazione di memoria per il calcolo delle frequenze dei valori di uscita non riuscita!\n" ANSI_COLOR_RESET);
			free(v_in);
			return 1;
		}

		if (!measure_manager(v_in, qubits_init_dim, nmeasure, freqs, nthreads))
		{
			free(v_in);
			return 1;
		}

		end = clock();

		printf(ANSI_COLOR_GREEN "Misurazione probabilistica dei valori di uscita effettuata con successo!\n" ANSI_COLOR_RESET);
		printf(ANSI_COLOR_GREEN "Tempo impiegato: %lfs\n" ANSI_COLOR_RESET, (double) (end - begin) / CLOCKS_PER_SEC);

		printf("\nLa " ANSI_COLOR_CYAN "distribuzione di probabilità" ANSI_COLOR_RESET " dei valori di uscita del circuito, stimata su " ANSI_COLOR_CYAN "%ld misurazioni" ANSI_COLOR_RESET ", è la seguente:\n", nmeasure);
		for (size_t i = 0; i < qubits_init_dim; i++)
		{
			double res = (double) freqs[i] / nmeasure;

			for (int j = nqubits - 1; j >= 0; j--) printf(ANSI_COLOR_CYAN "%ld" ANSI_COLOR_RESET, (i >> j) & 1);
			printf(ANSI_COLOR_CYAN " @ %.4f\n" ANSI_COLOR_RESET, res);
		}

		printf("\n");
	}

	free(v_in);

	return 0;
}