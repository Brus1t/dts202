CC=gcc
CFLAGS=-O2 -std=c11 -Wall -Wextra -Wshadow
TARGET=grayscale_omp

all: $(TARGET)
$(TARGET): grayscale_omp.c
	$(CC) $(CFLAGS) -fopenmp $< -o $@

run: $(TARGET)
	OMP_NUM_THREADS=4 ./$(TARGET) im.ppm im-gray.ppm

clean:
	rm -f $(TARGET) im-gray.ppm
