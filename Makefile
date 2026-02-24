CC = g++
CPPFLAGS = -fconcepts-diagnostics-depth=2 -fsanitize=address,undefined,signed-integer-overflow,pointer-compare,pointer-subtract,leak,bounds,pointer-overflow -O2 -Wall -Wextra -Wpedantic -std=c++23 -lm -I src

SRC_DIR   = src
BUILD_DIR = build
GENERATES = main.out
TRASH     = logs/*.log

SRCS   := $(shell find $(SRC_DIR) -name '*.cpp')
OBJS   := $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/%.o,$(SRCS))
DEPS   := $(OBJS:.o=.d)

.PHONY: all run clean distclean

all: main.out

run: main.out
	./main.out

main.out: $(OBJS)
	$(CC) $(CPPFLAGS) -o $@ $^

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) -MMD -MP -c -o $@ $<

-include $(DEPS)

trashbin:
	rm -f $(TRASH)

objclean:
	rm -rf $(BUILD_DIR)

distclean:
	rm -f $(GENERATES)

clean: trashbin objclean distclean