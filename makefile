CXX      ?= c++
CXXFLAGS ?= -O2 -std=c++17 -Wall -Wextra
LDLIBS   ?= -lncursesw

ifdef PREFIX
CXXFLAGS += -I$(PREFIX)/include
LDFLAGS  += -L$(PREFIX)/lib
endif

CXXFLAGS += -DNAVI_SYNTAX_DIR='"$(CURDIR)/syntax"'

SRCS := navi.cpp palette.cpp nanorc.cpp buffer.cpp config.cpp render.cpp
HDRS := palette.h nanorc.h buffer.h config.h render.h

navi: $(SRCS) $(HDRS) syntax/
	$(CXX) $(CXXFLAGS) $(SRCS) -o $@ $(LDFLAGS) $(LDLIBS)

syntax/:
	@echo "ERROR: syntax/ directory is missing." >&2
	@echo "Copy the .nanorc files from GNU nano into syntax/ before building." >&2
	@exit 1

clean:
	rm -f navi

.PHONY: clean
