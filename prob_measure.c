#include "prob_measure.h"



// Computes the probabilistic measurements on the circuit output (or a part of them, based on the number of threads given), if requested by the user
void *measure(void *arg)
{
  ThreadArgs_Measure *args = (ThreadArgs_Measure *) arg;         // Casting the void pointer to ThreadArgs_Measure makes its fields accessible

  double complex *v_in = args->v_in;
  size_t dim = args->dim;
  size_t nmeasure_thread = args->nmeasure_thread;
  size_t *freqs_thread = args->freqs_thread;
  unsigned int seed = args->seed;

  for (size_t i = 0; i < nmeasure_thread; i++)
	{
		double random = (double) rand_r(&seed) / RAND_MAX;           // Randomly selected sample (rand_r is the thread-safe version of rand)
		
    // Cumulative probability: basically, the state of the circuit (v_in) can be viewed as a probability distribution, and this probability distribution can as well
    // be viewed as a sort of "number line", going from 0.0 to 1.0; since the random sample is a number in that same range, we can keep adding to cum_prob the 
    // probabilities given by v_in, and if the sample is lower or equal to cum_prob, then it "falls into" the probability range of the last probability added
    double cum_prob = 0.0;                                       

		for (size_t j = 0; j < dim; j++)
		{
			cum_prob += pow(cabs(v_in[j]), 2);

      if (random <= cum_prob)
			{
			  freqs_thread[j]++;
			  break;
			}
		}
	}

  return NULL;
}


// Manages the multi-threaded computation of the probabilistic measurements on the circuit output
bool measure_manager(double complex *v_in, size_t dim, size_t nmeasure, size_t *freqs, size_t nthreads)
{
  pthread_t threads[nthreads];                                   // Array of TIDs (Thread IDs)
  ThreadArgs_Measure args[nthreads];                             // Array containing the arguments for each thread's task

  size_t measures_per_thread = nmeasure / nthreads;              // Number of measurements to be computed by each thread
  size_t rem = nmeasure % nthreads;                              // Leftover measurements

  // In this loop, each ThreadArgs_Measure struct is initialized with the right values, and a thread is created and launched with those arguments
  for (size_t i = 0; i < nthreads; i++)
  {
    args[i].v_in = v_in;
    args[i].dim = dim;
    args[i].nmeasure_thread = measures_per_thread + ((i < rem) ? 1 : 0);   // Number of measurements to be computed by each thread (plus eventual leftover measurements)

    args[i].freqs_thread = calloc(dim, sizeof(size_t));          // Using calloc instead of malloc initializes all the slots to 0
    if (args[i].freqs_thread == NULL)
    {
      printf(ANSI_COLOR_RED "ERRORE: allocazione di memoria per i valori di uscita misurati dal %ld° thread non riuscita!\n" ANSI_COLOR_RESET, i + 1);

      for (size_t j = 0; j < i; j++) {
        pthread_join(threads[j], NULL);
        free(args[j].freqs_thread);
      }

      return false;
    }

    args[i].seed = time(NULL) ^ i;                               // Bitwise XOR between time(NULL) and i, effectively creating a unique seed for each thread

    if (pthread_create(&threads[i], NULL, measure, &args[i]) != 0)
    {
      printf(ANSI_COLOR_RED "ERRORE: creazione del %ld° thread per la misurazione probabilistica dei valori di uscita del circuito non riuscita!\n" ANSI_COLOR_RESET, i + 1);
      
      free(args[i].freqs_thread); 
            
      for (size_t j = 0; j < i; j++) {
        pthread_join(threads[j], NULL);
        free(args[j].freqs_thread);
      }

      return false;
    }
  }

  for (size_t i = 0; i < nthreads; i++)
  {
    pthread_join(threads[i], NULL);                                        // After creating all the threads, the program waits for their completion

    for (size_t j = 0; j < dim; j++) freqs[j] += args[i].freqs_thread[j];  // The results obtained by each thread, and stored in their "private" arrays, are added to the "global" result array
    free(args[i].freqs_thread);                                            // After being added, the "private" array of the thread has no use
  }

  return true;
}