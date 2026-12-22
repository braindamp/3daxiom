CC = gcc
AR = ar
CPPFLAGS += -Iinclude -D_POSIX_C_SOURCE=200809L
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic
LDLIBS += -lm -lz

CLI := build/3daxiom
LIB := build/lib3daxiom.a
SHARED := build/lib3daxiom.so
LIB_OBJECTS := build/axiom.o build/projection.o build/design.o build/document.o build/view.o
OBJECTS := build/main.o $(LIB_OBJECTS)
DEPS := $(OBJECTS:.o=.d)

.PHONY: all clean
all: $(CLI) $(LIB) $(SHARED)

$(CLI): $(OBJECTS)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ $(LDLIBS)

$(LIB): $(LIB_OBJECTS)
	$(AR) rcs $@ $^

$(SHARED): $(LIB_OBJECTS)
	$(CC) $(CFLAGS) $(LDFLAGS) -shared -o $@ $^ $(LDLIBS)

$(LIB_OBJECTS): override CFLAGS += -fPIC

build/%.o: native/%.c Makefile | build
	$(CC) $(CPPFLAGS) $(CFLAGS) -ffp-contract=off -MMD -MP -c $< -o $@

build:
	mkdir -p $@

clean:
	$(RM) $(CLI) $(LIB) $(SHARED) $(OBJECTS) $(DEPS)

-include $(DEPS)
