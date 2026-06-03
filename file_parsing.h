#ifndef FILE_PARSING_H
#define FILE_PARSING_H

#include <complex.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "colors_printf.h"


// Struct for binding a quantum gate with its identifier and number of uses in the circuit
typedef struct {
  double complex *matrix;                                        // Allocated as a 1D array for simplicity
  char *name;                                                    // The name of the gate
  size_t dim;
  size_t uses;                                                   // The number of times the gate appears in the circuit
} QGate_t;


// Parses and returns the number of qubits on which the circuit operates
bool parse_nqubits(FILE *fqubits, size_t *nqubits);


// Parses and returns the initial states of the qubits on which the circuit operates 
bool parse_initialstates(FILE *fqubits, size_t qubits_init_dim, double complex *qubits_init);


// Parses and returns the quantum gates that make up the circuit
bool parse_gates(FILE *fcirc, size_t gate_dim, size_t *ngates, QGate_t **gates);


// Parses and returns the circuit of quantum gates to simulate
bool parse_circuit(FILE *fcirc, QGate_t *gates, size_t ngates, char ***circuit, size_t *circuit_dim);


// Parses and returns the number of measurements to do for the circuit given (defaults to 0 if none is given)
bool parse_nmeasure(FILE *fcirc, size_t *nmeasure);


#endif