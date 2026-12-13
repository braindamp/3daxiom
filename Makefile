CC = gcc
AR = ar
CPPFLAGS += -Iinclude -D_POSIX_C_SOURCE=200809L
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic

LIB := build/lib3daxiom.a
LIB_OBJECTS := build/axiom.o build/document.o
OBJECTS := $(LIB_OBJECTS)
DEPS := $(OBJECTS:.o=.d)

.PHONY: all clean
all: $(LIB)


$(LIB): $(LIB_OBJECTS)
	$(AR) rcs $@ $^

build/%.o: native/%.c | build
	$(CC) $(CPPFLAGS) $(CFLAGS) -ffp-contract=off -MMD -MP -c $< -o $@

build:
	mkdir -p $@

clean:
	$(RM) $(LIB) $(OBJECTS) $(DEPS)

-include $(DEPS)
