CC = gcc
CFLAGS = -Wall -Wextra -g
SRC_DIR = src
INC_DIR = include

# Find all .c files in the src directory
SRCS = $(wildcard $(SRC_DIR)/*.c)

# Output executable name
TARGET = harish

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) -I$(INC_DIR) -o $(TARGET) $(SRCS)

clean:
	rm -f $(TARGET)
