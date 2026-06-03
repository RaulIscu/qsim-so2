CC := gcc
CFLAGS := -Wall -O3 -flto
LDLIBS := -lm -pthread

qsim-so2: main.o cli_parsing.o file_parsing.o matrix_mult.o prob_measure.o
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

.PHONY: clean
clean:
	rm -f *.o
	rm -f qsim-so2