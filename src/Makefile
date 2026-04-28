CC       = gcc
AR       = ar rcs
RM       = rm -rf
FORMATER = clang-format

CFLAGS      = -Wall -Wextra -Werror -std=c11 -O2 -g
TEST_CFLAGS = $(filter-out -O2,$(CFLAGS)) -O0

SANITIZE_FLAGS = -fsanitize=address -fsanitize=leak -fsanitize=undefined -fsanitize=unreachable
ifdef SAN
CFLAGS += $(SANITIZE_FLAGS)
endif

SRC_DIR   = .
TEST_DIR  = ../tests/tests
BUILD_DIR = ../build
TEST_BUILD_DIR = ../build/tests

LIB      = s21_decimal.a

LIB_SRCS = $(shell find $(SRC_DIR) -name '*.c' | sort)
LIB_OBJS = $(patsubst $(SRC_DIR)/%.c, $(BUILD_DIR)/%.o, $(LIB_SRCS))

TEST_MAIN = $(TEST_DIR)/s21_decimal_test.c
TEST_SRCS = $(filter-out $(TEST_MAIN), $(shell find $(TEST_DIR) -name '*.c' | sort))
TEST_ALL_SRCS = $(TEST_MAIN) $(TEST_SRCS)
TEST_OBJS = $(patsubst $(TEST_DIR)/%.c, $(TEST_BUILD_DIR)/%.o, $(TEST_ALL_SRCS))

TEST_INC  = -I$(TEST_DIR) -I../tests

UNAME := $(shell uname -s)
ifeq ($(UNAME), Linux)
CHECK_LIBS = -lcheck -lm -lpthread -lrt -lsubunit
endif
ifeq ($(UNAME), Darwin)
CHECK_LIBS = -lcheck -lm -lpthread
endif

LEAKER       = valgrind
LEAKER_FLAGS = --leak-check=full --show-leak-kinds=all --track-origins=yes --verbose

.PHONY: all clean rebuild test leaks gcov_report style format $(LIB)

all: $(LIB)

$(LIB): $(LIB_OBJS)
	$(AR) $@ $^

# Компиляция .o для библиотеки
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# Компиляция .o для тестов
$(TEST_BUILD_DIR)/%.o: $(TEST_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(TEST_CFLAGS) $(TEST_INC) -c $< -o $@

# Линковка и запуск тестов
test: $(TEST_OBJS) $(LIB)
	$(CC) $(TEST_CFLAGS) $^ -o test_check $(CHECK_LIBS)
	./test_check

leaks: $(TEST_OBJS) $(LIB)
	$(CC) $(TEST_CFLAGS) $^ -o test_check $(CHECK_LIBS)
	$(LEAKER) $(LEAKER_FLAGS) ./test_check || true

gcov_report: clean
	$(CC) $(CFLAGS) $(TEST_INC) \
		$(LIB_SRCS) $(TEST_MAIN) $(TEST_SRCS) \
		-o test_check $(CHECK_LIBS)
	./test_check
	lcov -t "s21_decimal" -o coverage.info -c -d .
	genhtml -o report gcov_report.info
	open report/index.html
	$(MAKE) clean

# gcov_report:
#         $(MAKE) clean
#         $(CC) $(CFLAGS) $(GCOV_FLAGS) $(SRCS) $(TEST_STRING_SRCS) $(TEST_SSCANF_SRCS) $(TEST_SPRINTF_SRCS) $(TEST_EXTRA_SRCS) $(TEST_COMMON_SRCS) -o test_all $(TEST_LIBS)
#         ./test_all
#         lcov -t "gcov_report" -o gcov_report.info -c -d .
#         genhtml -o report gcov_report.info
#         open report/index.html
#         $(MAKE) clean

rebuild: clean all

clean:
	$(RM) $(BUILD_DIR) $(LIB) test_check *.gc* coverage.info report

style:
	$(FORMATER) -n $(shell find $(SRC_DIR) $(TEST_DIR) -name '*.c' -o -name '*.h')

format:
	$(FORMATER) -i $(shell find $(SRC_DIR) $(TEST_DIR) -name '*.c' -o -name '*.h')
