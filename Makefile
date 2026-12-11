CC = gcc
CFLAGS = -Wall -Wextra
TARGET = sed_simplified
SOURCES = main.c operations.c
OBJECTS = $(SOURCES:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $(TARGET)

# Каждый .c пересобирается, только если изменился он сам или operations.h
%.o: %.c operations.h
	$(CC) $(CFLAGS) -c $< -o $@

test: $(TARGET)
	sh tests/run_tests.sh

clean:
	rm -f $(OBJECTS) $(TARGET)

.PHONY: all test clean
