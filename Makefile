CXX ?= g++
CXXFLAGS ?= -O2 -Wall -Wextra -Wpedantic
CPPFLAGS += $(shell pkg-config --cflags libevdev x11 xtst)
LDLIBS += $(shell pkg-config --libs libevdev x11 xtst)

.PHONY: all clean

all: discord-ptt-forwarder-bin

discord-ptt-forwarder-bin: ptt-forwarder.cpp
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@ $(LDLIBS)

clean:
	rm -f discord-ptt-forwarder-bin
