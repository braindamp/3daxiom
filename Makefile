CC = gcc
AR = ar
CPPFLAGS += -Iinclude -D_POSIX_C_SOURCE=200809L
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic
LDLIBS += -lm -lz

CLI := build/3daxiom
LIB := build/lib3daxiom.a
LIB_OBJECTS := build/axiom.o build/projection.o build/design.o build/document.o build/view.o
OBJECTS := build/main.o $(LIB_OBJECTS)
DEPS := $(OBJECTS:.o=.d)

.PHONY: all clean
all: $(CLI) $(LIB)

$(CLI): $(OBJECTS)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ $(LDLIBS)

$(LIB): $(LIB_OBJECTS)
	$(AR) rcs $@ $^

build/%.o: native/%.c | build
	$(CC) $(CPPFLAGS) $(CFLAGS) -ffp-contract=off -MMD -MP -c $< -o $@

build:
	mkdir -p $@

clean:
	$(RM) $(CLI) $(LIB) $(OBJECTS) $(DEPS)

-include $(DEPS)
