#ifndef MATRIX_MULT_H
#define MATRIX_MULT_H

#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include "colors_printf.h"
#include "file_parsing.h"


typedef struct {
  double complex *m1_in;                                         // First operand: complex matrix of dim * dim numbers
  double complex *m2_in;                                         // Second operand: complex matrix of dim * dim numbers
  double complex *m_out;                                         // Result: complex matrix of dim * dim numbers 
  size_t dim;                                                    // Dimension of the matrices
  size_t start;                                                  // Starting row of the computation made by the thread (included)
  size_t end;                                                    // Ending row of the computation made by the thread (excluded)
} ThreadArgs_MatMatMult;

typedef struct {
  double complex *m_in;                                          // First operand: complex matrix of dim * dim numbers
  double complex *v_in;                                          // Second operand: complex vector of dim numbers
  double complex *v_out;                                         // Result: complex vector of dim numbers
  size_t dim;                                                    // Dimension of the matrix and of the vector
  size_t start;                                                  // Starting row of the computation made by the thread (included)
  size_t end;                                                    // Ending row of the computation made by the thread (excluded)
} ThreadArgs_MatVecMult;


// Computes the multiplication of two complex matrices (or a part of it, based on the number of threads given)
void *matrixmatrix_mult(void *arg);


// Computes the multiplication of a complex matrix and a complex vector (or a part of it, based on the number of threads given)
void *matrixvector_mult(void *arg);


// Manages the multi-threaded computation of the multiplication between two complex matrices
bool matrixmatrix_mult_manager(double complex *m1_in, double complex *m2_in, double complex *m_out, size_t dim, size_t nthreads);


// Manages the multi-threaded computation of the multiplication between a complex matrix and a complex vector
bool matrixvector_mult_manager(double complex *m_in, double complex *v_in, double complex *v_out, size_t dim, size_t nthreads);

#endif