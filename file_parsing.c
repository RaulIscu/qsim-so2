#include "file_parsing.h"



// Parses and returns the number of qubits on which the circuit operates
bool parse_nqubits(FILE *fqubits, size_t *nqubits)
{
  int nqubits_temp;                                              // Temporary variable for the number of qubits (size_t doesn't allow for negative numbers)

  if (fscanf(fqubits, " #qubits %d", &nqubits_temp) != 1)        // Searches for the #qubits directive in the file and parses the number of qubits
  {
    printf(ANSI_COLOR_RED "ERRORE: direttiva \"#qubits\" mancante o formato non valido!\n" ANSI_COLOR_RESET);
    return false;
  }

  if (nqubits_temp <= 0)                                         // The number of qubits must be greater than 0
  {
    printf(ANSI_COLOR_RED "ERRORE: numero di qubits non valido!\n" ANSI_COLOR_RESET);
    return false;
  }

  *nqubits = (size_t) nqubits_temp;

  return true;
}



// Parses and returns the initial states of the qubits on which the circuit operates 
bool parse_initialstates(FILE *fqubits, size_t qubits_init_dim, double complex *qubits_init)
{
  char c;
  if (fscanf(fqubits, " #init %c", &c) != 1 || c != '[')         // Searches for the #init directive in the file, placing the cursor right before the first number of the vector
  {
    printf(ANSI_COLOR_RED "ERRORE: direttiva \"#init\" mancante o formato non valido!\n" ANSI_COLOR_RESET);
    return false;
  }

  char buffer[24];                                               // Temporary buffer for the string containing the parsed complex number
  double real_part, imm_part;                                    // Variables for storing the real and imaginary part of each complex number 

  for (size_t i = 0; i < qubits_init_dim; i++) 
  {
    while ((c = fgetc(fqubits)) == ',' || c == ' ' || c == '\t' || c == '\n' || c == '\r')
    {
      // Continues to "consume" characters until a valid number is met
    }

    ungetc(c, fqubits);                                          // Goes back a character, since the first valid character is "consumed" by the loop as well

    // "%23[^], \t\n" means "read a maximum of 23 characters or until one of the following characters is met: ']', ' ', '\t', '\n'"
    // Allows to read the characters representing the whole complex number and storing them in the buffer, stopping when a space or the end of the vector is met
    // If fscanf doesn't return 1, either the number specified isn't in the right format or the vector contains less numbers than it should
    if (fscanf(fqubits, "%23[^], \t\n]", buffer) != 1)
    {
      printf(ANSI_COLOR_RED "ERRORE: valori contenuti nel vettore che segue la direttiva \"#init\" non validi!\n" ANSI_COLOR_RESET);
      return false;
    }
    else
    {
      if (sscanf(buffer, "%lf+i%lf", &real_part, &imm_part) == 2)          // n = real + I * imm
      {
        qubits_init[i] = real_part + I * imm_part;
      }
      else if (sscanf(buffer, "%lf-i%lf", &real_part, &imm_part) == 2)     // n = real - I * imm
      {
        qubits_init[i] = real_part - I * imm_part;
      }
      else if (sscanf(buffer, "%lf", &real_part) == 1)                     // n = real
      {
        qubits_init[i] = real_part;
      }
      else if (strcmp(buffer, "i") == 0)                                   // n = I
      {
        qubits_init[i] = I;
      }
      else if (strcmp(buffer, "-i") == 0)                                  // n = -I
      {
        qubits_init[i] = -I;
      }
      else
      {
        printf(ANSI_COLOR_RED "ERRORE: valori contenuti nel vettore che segue la direttiva \"#init\" non validi!\n" ANSI_COLOR_RESET);
        return false;
      }
    }
  }

  return true;
}



// Parses and returns the quantum gates that make up the circuit
bool parse_gates(FILE *fcirc, size_t gate_dim, size_t *ngates, QGate_t **gates)
{
  *ngates = 0;                                                   // Initializes the number of gates to 0
  char buffer[32];                                               // Temporary buffer for the words parsed from the file

  while (fscanf(fcirc, "%31s", buffer) == 1)
  {
    if (strcmp(buffer, "#define") == 0)    (*ngates)++;          // If a #define directive is met, it means that a new gate is being defined
    else if (strcmp(buffer, "#circ") == 0) break;                // If a #circ directive is met, it means that there are no more gate definitions
    else if (buffer[0] == '#')                                   // If an invalid directive is met, the functions returns an error
    {
      printf(ANSI_COLOR_RED "ERRORE: direttiva \"%s\" non valida!\n" ANSI_COLOR_RESET, buffer);
      return false;
    }
  }

  if (*ngates == 0)
  {
    printf(ANSI_COLOR_RED "ERRORE: non è stata trovata alcuna porta quantistica!\n" ANSI_COLOR_RESET);
    return false;
  }

  rewind(fcirc);                                                 // Place the cursor back at the start of the file

  *gates = malloc(*ngates * sizeof(QGate_t));            

  if (*gates == NULL)
  {
    printf(ANSI_COLOR_RED "ERRORE: allocazione di memoria per le porte quantistiche non riuscita!\n" ANSI_COLOR_RESET);
    return false;
  }

  // Iterates ngates times, and for each iteration it parses a quantum gate from the file, storing its name and values in the corresponding position in the
  // gates array (the gates array has been allocated dynamically at line 119)
  for (size_t i = 0; i < *ngates; i++) {                      
    while (fscanf(fcirc, "%31s", buffer) == 1)
    {
      if (strcmp(buffer, "#define") == 0) break;                 // Searches for a #define directive, placing the cursor right before the name of the gate
    }

    if (fscanf(fcirc, "%31s", buffer) != 1 || buffer[0] == '[')
    {
      printf(ANSI_COLOR_RED "ERRORE: nome della %ld° porta quantistica mancante o file interrotto!\n" ANSI_COLOR_RESET, i + 1);

      for (size_t j = 0; j < i; j++)
      {
        free((*gates)[j].name);
        free((*gates)[j].matrix);
      }
      free(*gates);
      
      return false;
    }

    (*gates)[i].name = malloc(strlen(buffer) + 1);               // Allocates memory for the gate name

    if ((*gates)[i].name == NULL)
    {
      printf(ANSI_COLOR_RED "ERRORE: allocazione di memoria per il nome della %ld° porta quantistica non riuscita!\n" ANSI_COLOR_RESET, i + 1);

      for (size_t j = 0; j < i; j++)
      {
        free((*gates)[j].name);
        free((*gates)[j].matrix);
      }
      free(*gates);

      return false;
    }

    strcpy((*gates)[i].name, buffer);                            // Copies the gate name from the buffer into the allocated memory

    (*gates)[i].dim = gate_dim * gate_dim;                                           // The gate contains gate_dim * gate_dim complex numbers
    (*gates)[i].matrix = calloc((*gates)[i].dim, sizeof(double complex));            // Allocates memory for the complex matrix associated to the gate

    if ((*gates)[i].matrix == NULL)
    {
      printf(ANSI_COLOR_RED "ERRORE: allocazione di memoria per i valori della %ld° porta quantistica non riuscita!\n" ANSI_COLOR_RESET, i + 1);

      free((*gates)[i].name);
      
      for (size_t j = 0; j < i; j++)
      {
        free((*gates)[j].name);
        free((*gates)[j].matrix);
      }
      
      free(*gates);
      
      return false;
    }
    
    char c;
    if (fscanf(fcirc, " %c", &c) != 1 || c != '[')               // Searches for start of the complex matrix, placing the cursor right before the first number
    {
      printf(ANSI_COLOR_RED "ERRORE: matrice complessa associata alla %ld° porta quantistica mancante o formato non valido!\n" ANSI_COLOR_RESET, i + 1);
      
      free((*gates)[i].name);
      free((*gates)[i].matrix);

      for (size_t j = 0; j < i; j++) 
      {
        free((*gates)[j].name);
        free((*gates)[j].matrix);
      }

      free(*gates);

      return false;
    }

    double real_part, imm_part;

    // Iterates (*gates)[i].dim times, and for each iteration it parses a complex number, storing it in the corresponding position in the matrix
    for (size_t k = 0; k < (*gates)[i].dim; k++)
    {
      while ((c = fgetc(fcirc)) == '(' || c == ')' || c == ',' || c == ' ' || c == '\t' || c == '\n' || c == '\r')
      {
        // Continues to "consume" characters until a valid number is met
      }

      ungetc(c, fcirc);                                          // Goes back a character, since the first valid character is "consumed" by the loop as well

      if (fscanf(fcirc, "%23[^])(, \t\n]", buffer) != 1)
      {
        printf(ANSI_COLOR_RED "ERRORE: valori contenuti nella matrice complessa associata alla %ld° porta quantistica non validi!\n" ANSI_COLOR_RESET, i + 1);

        free((*gates)[i].name);
        free((*gates)[i].matrix);

        for (size_t j = 0; j < i; j++) 
        {
          free((*gates)[j].name);
          free((*gates)[j].matrix);
        }

        free(*gates);

        return false;
      }
      
      if (sscanf(buffer, "%lf+i%lf", &real_part, &imm_part) == 2)          // n = real + I * imm
      {
        (*gates)[i].matrix[k] = real_part + I * imm_part;
      }
      else if (sscanf(buffer, "%lf-i%lf", &real_part, &imm_part) == 2)     // n = real - I * imm
      {
        (*gates)[i].matrix[k] = real_part - I * imm_part;
      }
      else if (sscanf(buffer, "%lf", &real_part) == 1)                     // n = real
      {
        (*gates)[i].matrix[k] = real_part + 0 * I;
      }
      else if (strcmp(buffer, "i") == 0)                                   // n = I
      {
        (*gates)[i].matrix[k] = 0.0 + I;
      }
      else if (strcmp(buffer, "-i") == 0)                                  // n = -I
      {
        (*gates)[i].matrix[k] = 0.0 - I;
      }
      else
      {
        printf(ANSI_COLOR_RED "ERRORE: valori contenuti nella matrice complessa associata alla %ld° porta quantistica non validi!\n" ANSI_COLOR_RESET, i + 1);

        free((*gates)[i].name);
        free((*gates)[i].matrix);

        for (size_t j = 0; j < i; j++)
        {
            free((*gates)[j].name);
            free((*gates)[j].matrix);
        }

        free(*gates);

        return false;
      }
    }

    while ((c = fgetc(fcirc)) == ')' || c == ' ' || c == '\t' || c == '\n' || c == '\r')
    {
      // Continues to "consume" characters until the end of the matrix is met
    }

    if (c != ']')
    {
      printf(ANSI_COLOR_RED "ERRORE: la matrice associata alla %ld° porta quantistica non è chiusa correttamente!\n" ANSI_COLOR_RESET, i + 1);

      free((*gates)[i].name);
      free((*gates)[i].matrix);

      for (size_t j = 0; j < i; j++) 
      {
          free((*gates)[j].name);
          free((*gates)[j].matrix);
      }

      free(*gates);
      
      return false;
    }
  }

  return true;
}



// Parses and returns the circuit of quantum gates to simulate
bool parse_circuit(FILE *fcirc, QGate_t *gates, size_t ngates, char ***circuit, size_t *circuit_dim)
{
  *circuit_dim = 0;                                              // Initializes the dimension of the circuit (how many gates are included in it) to 0
  char buffer[32];                                               // Temporary buffer for the words parsed from the file
  long pos = -1;                                                 // Variable for storing the position in the file (offset in bytes from the start) right after the #circ directive 

  while (fscanf(fcirc, " %31s", buffer) == 1)
  {
    if (strcmp(buffer, "#circ") == 0) 
    {
      pos = ftell(fcirc);                                        // Stores the position right after the #circ directive in pos 
      break;
    }
  }

  if (pos == -1)                                                 // If pos remains equal to -1, no #circ directive has been found
  {
    printf(ANSI_COLOR_RED "ERRORE: direttiva \"#circ\" mancante o formato non valido!\n" ANSI_COLOR_RESET);
    return false;
  }

  bool flag;                                                     // Boolean flag, true if the gate parsed from the circuit has been defined before, false otherwise
  while (fscanf(fcirc, " %31s", buffer) == 1)
  {
    if (strcmp(buffer, "measure") == 0) break;                   // If the string "measure" is parsed, then the circuit must have ended
    
    flag = false;
    for (size_t i = 0; i < ngates; i++)
    {
      if (strcmp(buffer, gates[i].name) == 0)
      {
        flag = true;
        break;
      }
    }

    if (flag) (*circuit_dim)++;                                  // If the gate parsed from the circuit has been defined before, it increases the circuit dimension by 1
    else 
    {
      printf(ANSI_COLOR_RED "ERRORE: porta quantistica \"%s\" specificata nel circuito non definita!\n" ANSI_COLOR_RESET, buffer);
      return false;
    }
  }

  if (*circuit_dim == 0)
  {
    printf(ANSI_COLOR_RED "ERRORE: nessun circuito trovato!\n" ANSI_COLOR_RESET);
    return false;
  }

  fseek(fcirc, pos, SEEK_SET);                                   // Places the cursor back at the start of the circuit

  *circuit = malloc(*circuit_dim * sizeof(char *));              // Allocates memory for an array of strings containing the names of the gates of the circuit

  if (*circuit == NULL)
  {
    printf(ANSI_COLOR_RED "ERRORE: allocazione di memoria per il circuito quantistico non riuscita!\n" ANSI_COLOR_RESET);
    return false;
  }

  // Iterates *circuit_dim times, and for each iteration it parses the name of a gate of the circuit, storing it in the corresponding position in the array
  for (size_t i = 0; i < *circuit_dim; i++)
  {
    if (fscanf(fcirc, " %31s", buffer) != 1)
    {
      printf(ANSI_COLOR_RED "ERRORE: lettura della %ld° porta quantistica del circuito non riuscita!\n" ANSI_COLOR_RESET, i + 1);

      for (size_t j = 0; j < i; j++) free((*circuit)[j]);
      free(*circuit);

      return false;
    }

    (*circuit)[i] = malloc(strlen(buffer) + 1);                  // Allocates memory for the gate name

    if ((*circuit)[i] == NULL)
    {
      printf(ANSI_COLOR_RED "ERRORE: allocazione di memoria per la %ld° porta quantistica del circuito non riuscita!\n" ANSI_COLOR_RESET, i + 1);
        
      for (size_t j = 0; j < i; j++) free((*circuit)[j]);
      free(*circuit);

      return false;
    }

    strcpy((*circuit)[i], buffer);                               // Copies the gate name from the buffer into the allocated memory 
  }

  for (size_t i = 0; i < ngates; i++) gates[i].uses = 0;         // Initializes to 0 the number of times each gate appears in the circuit
  for (size_t i = 0; i < *circuit_dim; i++)                      // Loop that sets the number of uses for each gate by looking up each circuit entry
  {
    char *name = (*circuit)[i];
    int index = -1;

    for (size_t j = 0; j < ngates; j++)
    {
      if (strcmp(name, gates[j].name) == 0)
      {
        index = j;
        break;
      }
    }

    if (index != -1) gates[index].uses++;
  }

  return true;
}



// Parses and returns the number of measurements to do for the circuit given (defaults to 0 if none is given)
bool parse_nmeasure(FILE *fcirc, size_t *nmeasure)
{
  int nmeasure_temp;                                             // Temporary variable for the number of qubits (size_t doesn't allow for negative numbers)
  char buffer[32];                                               // Temporary buffer for the words parsed from the file

  // If fscanf doesn't return 1, it means that the file ends after the quantum circuit, and in that case it is assumed that no measurement
  // will be done (in that case, the value of *nmeasure becomes 0)
  if (fscanf(fcirc, " %31s", buffer) != 1)                       
  {
    *nmeasure = 0;
    return true;
  }

  if (strcmp(buffer, "measure") != 0)                            // If an istruction is specified after the circuit, but that istruction isn't "measure"...
  {
    printf(ANSI_COLOR_RED "ERRORE: trovata istruzione sconosciuta \"%s\" alla fine del circuito!\n" ANSI_COLOR_RESET, buffer);
    return false;
  }
  
  if (fscanf(fcirc, " %d", &nmeasure_temp) != 1)                 
  {
    printf(ANSI_COLOR_RED "ERRORE: trovata istruzione per misurazioni probabilistiche, ma numero di misurazioni non specificato!\n" ANSI_COLOR_RESET);
    return false;
  }

  if (nmeasure_temp <= 0)
  {
    printf(ANSI_COLOR_RED "ERRORE: il numero di misurazioni specificato deve essere maggiore di 0!\n" ANSI_COLOR_RESET);
    return false;
  }

  *nmeasure = (size_t) nmeasure_temp;

  return true;
}