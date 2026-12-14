CXX      ?= g++
CXXFLAGS ?= -O2 -std=c++17 -Wall -Wextra
LDLIBS   ?= -lncursesw

SRCS := navi.cpp palette.cpp nanorc.cpp buffer.cpp config.cpp render.cpp
HDRS := palette.h nanorc.h buffer.h config.h render.h

navi: $(SRCS) $(HDRS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $@ $(LDLIBS)

clean:
	rm -f navi
