#ifndef PROB_MEASURE_H
#define PROB_MEASURE_H

#include <complex.h>
#include <math.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include "colors_printf.h"

typedef struct {
  double complex *v_in;                                          // Array containing the final state of the quantum circuit
  size_t dim;                                                    // Dimension of v_in
  size_t nmeasure_thread;                                        // Number of measurements to be done by a specific thread
  size_t *freqs_thread;                                          // Array containing the results of the measurements done by the thread
  unsigned int seed;                                             // Private seed to initialise the thread's random engine
} ThreadArgs_Measure;


// Computes the probabilistic measurements on the circuit output (or a part of them, based on the number of threads given), if requested by the user
void *measure(void *arg);


// Manages the multi-threaded computation of the probabilistic measurements on the circuit output
bool measure_manager(double complex *v_in, size_t dim, size_t nmeasure, size_t *freqs, size_t nthreads);


#endif