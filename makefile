# Makefile

# Compiler
CC = gcc

# Compiler flags
CFLAGS = -Wall -Wextra -g

# Executable name
TARGET = a.out

# Source files
SRCS = $(wildcard src/*.c)

# Object files (replace .c with .o for each source file)
OBJS = $(SRCS:.c=.o)

# Default target (first target in the file)
all: $(TARGET)

# Link object files to create the final executable
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

# Rebuild when a header changes
$(OBJS): $(wildcard src/*.h)

# Compile .c files to .o object files
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Clean up compiled files
clean:
	rm -f $(OBJS) $(TARGET)
