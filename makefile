CXX      ?= c++
CXXFLAGS ?= -O2 -std=c++17 -Wall -Wextra
LDLIBS   ?= -lncursesw

PREFIX     ?= /usr/local
BINDIR     ?= $(PREFIX)/bin
MANDIR     ?= $(PREFIX)/share/man
DATADIR    ?= $(PREFIX)/share
NAVI_SYNTAX_DIR ?= $(CURDIR)/syntax

ifdef PREFIX
CXXFLAGS += -I$(PREFIX)/include
LDFLAGS  += -L$(PREFIX)/lib
endif

CXXFLAGS += -DNAVI_SYNTAX_DIR='"$(NAVI_SYNTAX_DIR)"'

SRCS := navi.cpp palette.cpp nanorc.cpp buffer.cpp config.cpp render.cpp
HDRS := palette.h nanorc.h buffer.h config.h render.h

navi: $(SRCS) $(HDRS) syntax/
	$(CXX) $(CXXFLAGS) $(SRCS) -o $@ $(LDFLAGS) $(LDLIBS)

syntax/:
	@echo "ERROR: syntax/ directory is missing." >&2
	@echo "Copy the .nanorc files from GNU nano into syntax/ before building." >&2
	@exit 1

test: .nanorc-test .config-test
	./.nanorc-test
	./.config-test
	rm -f .nanorc-test .config-test

.nanorc-test: tests/nanorc_test.cpp nanorc.cpp nanorc.h palette.cpp palette.h
	$(CXX) $(CXXFLAGS) -I. tests/nanorc_test.cpp nanorc.cpp palette.cpp -o $@ $(LDFLAGS) $(LDLIBS)

.config-test: tests/config_test.cpp config.cpp config.h
	$(CXX) $(CXXFLAGS) -UNAVI_SYNTAX_DIR -I. tests/config_test.cpp config.cpp -o $@ $(LDFLAGS) $(LDLIBS)

clean:
	rm -f navi .nanorc-test .config-test

install:
	$(MAKE) clean
	$(MAKE) NAVI_SYNTAX_DIR=$(PREFIX)/share/navi/syntax
	install -d $(DESTDIR)$(BINDIR)
	install -m 755 navi $(DESTDIR)$(BINDIR)/navi
	install -d $(DESTDIR)$(MANDIR)/man1
	install -m 644 navi.1 $(DESTDIR)$(MANDIR)/man1/navi.1
	install -d $(DESTDIR)$(PREFIX)/share/navi/syntax
	install -m 644 syntax/*.nanorc $(DESTDIR)$(PREFIX)/share/navi/syntax/

uninstall:
	rm -f $(DESTDIR)$(BINDIR)/navi
	rm -f $(DESTDIR)$(MANDIR)/man1/navi.1
	rm -rf $(DESTDIR)$(PREFIX)/share/navi

.PHONY: clean test install uninstall
