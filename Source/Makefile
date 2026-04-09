CC     = gcc
CFLAGS = -Wall -Wextra -std=c99 -pedantic
TARGET = parser

.PHONY: all clean test

all: $(TARGET)

$(TARGET): parser.c
	$(CC) $(CFLAGS) -o $(TARGET) parser.c

test: $(TARGET)
	@echo "=== Test 1: Basic valid program ==="
	./$(TARGET) test1.cm
	@echo ""
	@echo "=== Test 2: Arrays, while, if-else ==="
	./$(TARGET) test2.cm
	@echo ""
	@echo "=== Test 3: Nested if-else, all relops ==="
	./$(TARGET) test3.cm
	@echo ""
	@echo "=== Test 4 (Error): Missing program name ==="
	./$(TARGET) test4_err.cm; true
	@echo ""
	@echo "=== Test 5 (Error): Missing '=' in assignment ==="
	./$(TARGET) test5_err.cm; true
	@echo ""
	@echo "=== Test 6 (Error): Missing ')' in while condition ==="
	./$(TARGET) test6_err.cm; true

clean:
	rm -f $(TARGET) parser.exe
