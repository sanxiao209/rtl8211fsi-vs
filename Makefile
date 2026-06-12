CC      ?= gcc
CFLAGS  ?= -Wall -Wextra -Werror -Wno-unused-parameter -std=gnu11 -g -O0

MOCK_DIR = tests/mocks
SRC      = realtek.c
TEST_SRC = tests/test_realtek.c
TEST_BIN = tests/test_realtek

.PHONY: test clean

test: $(TEST_BIN)
	./$(TEST_BIN)

$(TEST_BIN): $(TEST_SRC) $(SRC) $(wildcard $(MOCK_DIR)/linux/*.h)
	$(CC) $(CFLAGS) -I$(MOCK_DIR) -o $@ $(TEST_SRC)

clean:
	rm -f $(TEST_BIN)
