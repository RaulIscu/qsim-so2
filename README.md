# Simulatore di Circuiti Quantistici in C

Questo progetto consiste in un **simulatore di circuiti quantistici**, rappresentati principalmente da:
- **qubits**, di cui sono forniti gli stati iniziali;
- **porte quantistiche**, equivalenti a matrici bidimensionali di numeri complessi.

Il simulatore permette di ottenere lo **stato finale** del circuito simulato, ottenuto in seguito a una fase di **evoluzione unitaria** guidata dall'applicazione (in ordine) delle varie porte quantistiche definite, ed eventualmente anche una **misurazione probabilistica sui possibili valori di uscita** del circuito, se indicato dall'utente esecutore.

Il progetto è realizzato interamente in **C**, esclusivamente utilizzando librerie standard.

___

### Informazioni generali

Nome e cognome: **Raul Iscu Lacatusu**  
Matricola: **2178309**  
Appello di riferimento: **Sistemi Operativi 2 (giugno 2026)**

___

### Funzionamento

Una volta eseguito il programma, la prima cosa di cui esso si occuperà sarà il **parsing della CLI**, leggendo il path dei **file contenenti i dati necessari** per l'esecuzione, il **numero di threads da utilizzare** per la computazione, e un'eventuale opzione aggiuntiva che permette di decidere l'ammontare di informazioni e di risultati da stampare a schermo.

La prossima fase dell'esecuzione è quella destinata al **parsing del file contenente i dati sui qubits** del circuito quantistico da simulare, dunque il **numero $n$ di qubits** da considerare e il **vettore di $2^n$ numeri complessi** che descrive il loro **stato iniziale**.

>Quest'ultimo vettore viene allocato dinamicamente non appena il programma ottiene con successo il numero $n$ di qubits da considerare.

A questo punto, si passa al **parsing del file contenente i dati sulle porte quantistiche**, dunque il **numero di porte quantistiche** definite e a disposizione del programma, le **porte quantistiche** effettive (dotate non solo di una matrice bidimensionale di $2^n \times 2^n$, ma anche di una stringa identificativa), e il **circuito quantistico da simulare** a partire dalle porte quantistiche fornite in precedenza. 

> **Ogni porta quantistica viene memorizzata tramite una struttura** che permette di inserire la **matrice di numeri complessi** effettiva, l'**identificatore**, la **dimensione della matrice** (si intende, la lunghezza di un suo lato, dunque $2^n$) e il **numero di volte che la porta in questione compare nel circuito** da simulare; tutte le porte quantistiche definite nel file di input vengono, poi, salvate in un array allocato dinamicamente. Per quanto riguarda **il circuito da simulare**, invece, **viene memorizzato come un array di stringhe** allocato dinamicamente, che conterrà gli identificatori delle porte quantistiche da considerare nel circuito (in ordine).

Inoltre, se l'utente esecutore lo desidera, può inserire nel file di input, subito dopo il circuito da simulare, una **direttiva per indicare il numero di misurazioni** da effettuare, in seguito, sullo stato finale del circuito, in modo da **prevedere in modo probabilistico i valori di uscita del circuito**.

Finito il parsing di tutti i dati e i file ricevuti in input, il programma è pronto a entrare nella fase di **evoluzione unitaria** del circuito.

>Subito prima di questa fase, il programma controlla se le porte quantistiche definite in precedenza vengono effettivamente utilizzate nel circuito, e in caso contrario provvede ad eliminarle dalla memoria, essendo di fatto inutili (ciò porta a una notevole ottimizzazione, soprattutto a livello spaziale).

In questa fase, le porte quantistiche del circuito vengono **applicate una dopo l'altra (in ordine) allo stato del circuito** (che naturalmente varierà in seguito a ogni applicazione), partendo dallo stato iniziale fino ad arrivare a uno stato finale, espresso sempre come un vettore di $2^n$ numeri complessi. L'applicazione in questione avviene tramite un **prodotto matrice-vettore**, prodotto che viene eseguito in **multi-threading**, suddividendo il carico di lavoro quasi equamente tra più threads (il cui numero è stato indicato dall'utente al momento dell'esecuzione del programma).

>Dopo l'applicazione di ciascuna porta quantistica allo stato del circuito, se tale porta non è più utilizzata successivamente nel circuito essa viene eliminata, ottimizzando ulteriormente l'utilizzo della memoria.

Infine, dopo aver ottenuto lo stato finale del circuito, se l'utente lo ha indicato si passerà alla fase di **misurazione probabilistica dei valori di uscita del circuito**, effettuata considerando lo stato finale del circuito come una distribuzione di probabilità, campionando ripetutamente valori casuali e osservando la frequenza di comparsa dei vari valori. Anche questa fase, come quella di evoluzione unitaria, verrà svolta in **multi-threading**, suddividendo il numero di campionamenti quasi equamente tra lo stesso numero di threads.

##### Struttura

Ciascuna delle fasi di esecuzione descritte vengono **gestite modularmente tramite funzioni**, definite nei vari file sorgente e chiamate poi nel file principale `main.c`. **Ciascuna delle funzioni chiamate restituisce un valore booleano**, che sarà pari a `false` nell'eventualità in cui avvenga un qualche errore durante l'esecuzione della funzione in questione, e pari a `true` se quest'ultima completerà la sua esecuzione correttamente. In particolare, la maggior parte degli errori restituiti dalle funzioni saranno "fatali", dunque **il programma terminerà la sua esecuzione se si incontrerà un errore** di qualche tipo. 

L'alta modularità del codice sorgente permette anche un facile **monitoraggio delle performance** di esecuzione dello stesso: ciascuna delle fasi di cui si è parlato in precedenza viene strettamente monitorata, e il tempo impiegato dal calcolatore per la sua esecuzione viene stampato a schermo in caso di successo.

___

### File sorgente

Il codice sorgente del progetto è suddiviso nei seguenti file:
- **`main.c`**: da qui parte l'esecuzione del programma, contiene le varie **chiamate a funzione** necessarie per il funzionamento dello stesso, la **dichiarazione di pressoché tutte le variabili e strutture dati** utilizzate, e la **stampa a schermo delle informazioni utili** all'utente (fatta eccezione per buona parte degli errori, che vengono invece gestiti in prima persona dalle funzioni)
- **`cli_parsing.c`** / **`cli_parsing.h`**: contengono la definizione della **funzione di parsing della CLI**
- **`file_parsing.c`** / **`file_parsing.h`**: contengono la definizione delle **funzioni di parsing dei file di input**, ossia il file contenente i dati iniziali sui qubits del circuito e il file contenente i dati sulle porte quantistiche e sul circuito costruito a partire da esse
- **`matrix_mult.c`** / **`matrix_mult.h`**: contengono la definizione delle **funzioni dedicate al prodotto matriciale multi-threaded** (in particolare, ci sono due funzioni "worker", che svolgono il lavoro effettivo e che saranno le funzioni eseguite dai threads, e due funzioni "manager", che creano i threads e gestiscono l'assegnazione del lavoro ad essi)
- **`prob_measure.c`** / **`prob_measure.h`**: contengono la definizione delle **funzioni dedicate alle misurazioni probabilistiche multi-threaded** (anche in questo caso, troviamo una funzione "worker" e una funzione "manager")
- **`colors_printf.h`**: rappresenta una sorta di "**libreria per colori**", contenente la definizione di alcune costanti utili per colorare il testo stampato a schermo

___

### Manuale di utilizzo

Il progetto dispone di un **makefile**, dunque per **compilare il progetto in un eseguibile** basterà eseguire il comando:

```
make
```

nella directory contenente i file sorgente. Fare ciò porterà alla pre-compilazione dei vari file-oggetto `.o` e, in seguito, alla compilazione dell'eseguibile **`qsim-so2`**. Se, dopo aver compilato tali file, si vuole per qualche motivo eliminarli, lo si potrà fare comodamente eseguendo il comando:

```
make clean
```

Per poter **eseguire il programma**, si dovrà eseguire il file `qsim-so2` specificando alcune opzioni. In generale, il comando da eseguire assume la seguente forma:

```
./qsim-so2 -q q_file -c c_file -t nthreads [-v] [-V]
```

Approfondiamo le **opzioni obbligatorie**:
- l'opzione **`-q`**, avente **argomento obbligatorio**, dovrà precedere il **path del file contenente i dati sui qubits** (il path può essere assoluto o relativo alla directory corrente);
- l'opzione **`-c`**, avente **argomento obbligatorio**, dovrà precedere il **path del file contenente i dati sulle porte quantistiche e sul circuito** ottenuto a partire da esse (il path può essere assoluto o relativo alla directory corrente);
- l'opzione **`-t`**, avente **argomento obbligatorio**, dovrà precedere il **numero di threads da utilizzare durante l'esecuzione**, numero che dovrà necessariamente essere maggiore di 0 (ovviamente, tale scelta avrà effetto solo nelle fasi multi-threaded dell'esecuzione).

Le opzioni possono essere inserite **in qualsiasi ordine** si desideri, e a ciascuna di esse corrisponde una versione "**long-form**", preceduta da due trattini (`--`) invece che da uno (`-`). In particolare:
- **`--qubits`** corrisponde a `-q`;
- **`--matrix-circuit`** corrisponde a `-c`;
- **`--threads`** corrispodne a `-t`.

Per quanto riguarda le **opzioni facoltative `-v` e `-V`**, esse vengono utilizzate per esprimere il **livello di verbosità** dell'output del programma. In particolare, la verbosità del programma può essere settata a **3 livelli**:
- **0**, o "**not verbose**", in cui il programma si limiterà a stampare le informazioni essenziali sull'esecuzione del programma, come i risultati finali o l'inizio e la fine delle varie fasi;
- **1**, o "**verbose**", in cui il programma fornirà maggiori dettagli sulle fasi di esecuzione del programma e sui dati ottenuti;
- **2**, o "**very verbose**", in cui il programma fornirà tutte le informazioni e i dettagli possibili, inclusi tutti i numeri complessi contenuti nelle varie porte quantistiche (eventualmente, se la matrice complessa relativa a una porta risulta troppo grande per essere stampata a schermo, il suo contenuto verrà scritto in un file di log), gli stati parziali del circuito durante l'evoluzione unitaria, ecc. ecc.

Non specificare né l'opzione `-v` né l'opzione `-V` imposterà il livello di verbosità a 0; specificare solamente l'opzione `-v` imposterà il livello di verbosità a 1; specificare solamente l'opzione `-V`, o sia l'opzione `-v` che l'opzione `-V` imposterà il livello di verbosità a 2. Inoltre, anche queste opzioni hanno la loro versione **long-form**:
- **`--verbose`** corrisponde a `-v`;
- **`--very-verbose`** corrisponde a `-V`.

A scopo esemplificativo, di seguito si forniscono alcuni **esempi di esecuzione valida** del programma:

```
./qsim-so2 -q qfile1.q -c cfile1.q -t 8 -v
./qsim-so2 -t 1 -q qfile2.txt -c cfile2.txt
./qsim-so2 -q qfile3.ex -V -c cfile3.q -t 16 -v
```