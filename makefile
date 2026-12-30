CXX      ?= c++
CXXFLAGS ?= -O2 -std=c++17 -Wall -Wextra
LDLIBS   ?= -lncursesw

PREFIX     ?= /usr/local
BINDIR     ?= $(PREFIX)/bin
MANDIR     ?= $(PREFIX)/share/man
DATADIR    ?= $(PREFIX)/share
FATE_SYNTAX_DIR ?= $(CURDIR)/nano/syntax

ifdef PREFIX
CXXFLAGS += -I$(PREFIX)/include
LDFLAGS  += -L$(PREFIX)/lib
endif

FATE_CPPFLAGS := -DNCURSES_WIDECHAR=1 -DFATE_SYNTAX_DIR='"$(FATE_SYNTAX_DIR)"'

SRCS := src/fate.cpp src/pages.cpp src/palette.cpp src/nanorc.cpp src/buffer.cpp src/config.cpp src/render.cpp
HDRS := src/keys.h src/paste.h src/text_cells.h src/pages.h src/palette.h src/nanorc.h src/buffer.h src/config.h src/render.h

fate: $(SRCS) $(HDRS) makefile nano/syntax/
	$(CXX) $(CPPFLAGS) $(FATE_CPPFLAGS) $(CXXFLAGS) $(SRCS) -o $@ $(LDFLAGS) $(LDLIBS)

nano/syntax/:
	@if [ ! -d "$@" ]; then \
	    echo "ERROR: nano/syntax/ directory is missing." >&2; \
	    echo "Copy the .nanorc files from GNU nano into nano/syntax/ before building." >&2; \
	    exit 1; \
	fi

test: .nanorc-test .config-test .buffer-test .render-test
	./.nanorc-test
	./.config-test
	./.buffer-test
	./.render-test
	rm -f .nanorc-test .config-test .buffer-test .render-test

.render-test: tests/render_test.cpp src/pages.cpp src/render.cpp src/palette.cpp src/buffer.cpp $(HDRS)
	$(CXX) $(CPPFLAGS) $(FATE_CPPFLAGS) $(CXXFLAGS) -Isrc tests/render_test.cpp src/pages.cpp src/render.cpp src/palette.cpp src/buffer.cpp -o $@ $(LDFLAGS) $(LDLIBS)

.buffer-test: tests/buffer_test.cpp src/buffer.cpp src/buffer.h src/text_cells.h
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -Isrc tests/buffer_test.cpp src/buffer.cpp -o $@ $(LDFLAGS)

.nanorc-test: tests/nanorc_test.cpp src/nanorc.cpp src/nanorc.h src/palette.cpp src/palette.h
	$(CXX) $(CPPFLAGS) $(FATE_CPPFLAGS) $(CXXFLAGS) -Isrc tests/nanorc_test.cpp src/nanorc.cpp src/palette.cpp -o $@ $(LDFLAGS) $(LDLIBS)

.config-test: tests/config_test.cpp src/config.cpp src/config.h
	$(CXX) $(CPPFLAGS) -UFATE_SYNTAX_DIR $(CXXFLAGS) -Isrc tests/config_test.cpp src/config.cpp -o $@ $(LDFLAGS) $(LDLIBS)

clean:
	rm -f fate .nanorc-test .config-test .buffer-test .render-test

install:
	$(MAKE) clean
	$(MAKE) FATE_SYNTAX_DIR=$(PREFIX)/share/fate/syntax
	install -d $(DESTDIR)$(BINDIR)
	install -m 755 fate $(DESTDIR)$(BINDIR)/fate
	install -d $(DESTDIR)$(MANDIR)/man1
	install -m 644 fate.1 $(DESTDIR)$(MANDIR)/man1/fate.1
	install -d $(DESTDIR)$(PREFIX)/share/fate/syntax
	install -m 644 nano/syntax/*.nanorc $(DESTDIR)$(PREFIX)/share/fate/syntax/

uninstall:
	rm -f $(DESTDIR)$(BINDIR)/fate
	rm -f $(DESTDIR)$(MANDIR)/man1/fate.1
	rm -rf $(DESTDIR)$(PREFIX)/share/fate

.PHONY: clean test install uninstall
