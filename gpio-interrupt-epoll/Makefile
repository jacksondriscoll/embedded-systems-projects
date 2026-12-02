CC = gcc
CFLAGS = -Wall -Wextra -std=c11
TARGET = lab4
SRC = lab4.c

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC) -pthread

clean:
	rm -f $(TARGET)