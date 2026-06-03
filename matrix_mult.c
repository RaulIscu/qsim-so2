#include "matrix_mult.h"



// Computes the multiplication of two complex matrices (or a part of it, based on the number of threads given)
void *matrixmatrix_mult(void *arg)
{
  ThreadArgs_MatMatMult *args = (ThreadArgs_MatMatMult *) arg;             // Casting the void pointer to ThreadArgs_MatMatMult makes its fields accessible

  double complex *m1_in = args->m1_in;
  double complex *m2_in = args->m2_in;
  double complex *m_out = args->m_out;
  size_t dim = args->dim;
  size_t start = args->start;
  size_t end = args->end;

  // In this first double loop, the thread resets the cells of m_out to which it has access, in order to prevent them containing garbage values
  for (size_t i = start; i < end; i++)
  {
    for (size_t j = 0; j < dim; j++) m_out[i * dim + j] = 0.0 + 0.0 * I;
  }

  // The multiplication of the two complex matrices (or, to be more precise, of the two chunks of the matrices) is based on the following triple nested loop
  // For optimization purposes, the standard approach has been sligthly modified by "swapping" the two inner-most loops: this has been made in order to
  // allow a contiguous access to memory for reading both operand matrices, leading to more cache hits and less overhead
  for (size_t i = start; i < end; i++)
  {
    for (size_t k = 0; k < dim; k++)
    {
      double complex num = m1_in[i * dim + k];
      for (size_t j = 0; j < dim; j++) m_out[i * dim + j] += num * m2_in[k * dim + j];
    }
  }

  return NULL;
}


// Computes the multiplication of a complex matrix and a complex vector (or a part of it, based on the number of threads given)
void *matrixvector_mult(void *arg)
{
  ThreadArgs_MatVecMult *args = (ThreadArgs_MatVecMult *) arg;             // Casting the void pointer to ThreadArgs_MatVecMult makes its fields accessible

  double complex *m_in = args->m_in;
  double complex *v_in = args->v_in;
  double complex *v_out = args->v_out;
  size_t dim = args->dim;
  size_t start = args->start;
  size_t end = args->end;

  // The multiplication of the complex matrix and complex vector (or, to be more precise, of the two chunks) is based on the following double nested loop
  for (size_t i = start; i < end; i++)
  {
    double complex sum = 0.0 + 0.0 * I;

    for (size_t j = 0; j < dim; j++) sum += m_in[i * dim + j] * v_in[j];
    v_out[i] = sum;
  }

  return NULL;
}


// Manages the multi-threaded computation of the multiplication between two complex matrices
bool matrixmatrix_mult_manager(double complex *m1_in, double complex *m2_in, double complex *m_out, size_t dim, size_t nthreads)
{
  pthread_t threads[nthreads];                                   // Array of TIDs (Thread IDs)
  ThreadArgs_MatMatMult args[nthreads];                          // Array containing the arguments for each thread's task

  size_t rows_per_thread = dim / nthreads;                       // Number of matrix rows to be considered by each thread
  size_t rem = dim % nthreads;                                   // Leftover rows
  size_t current_row = 0;

  // In this loop, each ThreadArgs_MatMatMult struct is initialized with the right values, and a thread is created and launched with those arguments
  for (size_t i = 0; i < nthreads; i++)
  {
    args[i].m1_in = m1_in;
    args[i].m2_in = m2_in;
    args[i].m_out = m_out;
    args[i].dim = dim;

    size_t new_rows_per_thread = rows_per_thread + ((i < rem) ? 1 : 0);    // Number of matrix rows to be considered by each thread (plus eventual leftover rows)

    args[i].start = current_row;
    args[i].end = current_row + new_rows_per_thread;

    current_row += new_rows_per_thread;

    if (pthread_create(&threads[i], NULL, matrixmatrix_mult, &args[i]) != 0)
    {
      printf(ANSI_COLOR_RED "ERRORE: creazione di un thread per il calcolo di un prodotto matrice-matrice non riuscita!\n" ANSI_COLOR_RESET);
      for (size_t j = 0; j < i; j++) pthread_join(threads[j], NULL);

      return false;
    }
  }

  for (size_t i = 0; i < nthreads; i++) pthread_join(threads[i], NULL);    // After creating all the threads, the program waits for their completion

  return true;
}


// Manages the multi-threaded computation of the multiplication between a complex matrix and a complex vector
bool matrixvector_mult_manager(double complex *m_in, double complex *v_in, double complex *v_out, size_t dim, size_t nthreads)
{
  pthread_t threads[nthreads];                                   // Array of TIDs (Thread IDs)
  ThreadArgs_MatVecMult args[nthreads];                          // Array containing the arguments for each thread's task

  size_t rows_per_thread = dim / nthreads;                       // Number of matrix rows to be considered by each thread
  size_t rem = dim % nthreads;                                   // Leftover rows
  size_t current_row = 0;

  // In this loop, each ThreadArgs_MatVecMult struct is initialized with the right values, and a thread is created and launched with those arguments
  for (size_t i = 0; i < nthreads; i++)
  {
    args[i].m_in = m_in;
    args[i].v_in = v_in;
    args[i].v_out = v_out;
    args[i].dim = dim;

    size_t new_rows_per_thread = rows_per_thread + ((i < rem) ? 1 : 0);    // Number of matrix rows to be considered by each thread (plus eventual leftover rows)
    args[i].start = current_row;
    args[i].end = current_row + new_rows_per_thread;

    current_row += new_rows_per_thread;

    if (pthread_create(&threads[i], NULL, matrixvector_mult, &args[i]) != 0)
    {
      printf(ANSI_COLOR_RED "ERRORE: creazione di un thread per il calcolo di un prodotto matrice-vettore non riuscita!\n" ANSI_COLOR_RESET);
      for (size_t j = 0; j < i; j++) pthread_join(threads[j], NULL);

      return false;
    }
  }

  for (size_t i = 0; i < nthreads; i++) pthread_join(threads[i], NULL);    // After creating all the threads, the program waits for their completion

  return true;
}