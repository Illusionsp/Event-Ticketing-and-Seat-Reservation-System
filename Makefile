# EventPro - C++17 + X11 desktop GUI.
# Usage: make        (build)
#        make run    (build and start the GUI)
#        make clean  (delete the program)
CXX      = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -I.
LDLIBS   = -lX11
HEADERS  = ui/core.h $(wildcard algorithms/*.h)

EventPro: ui/gui.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -o EventPro ui/gui.cpp $(LDLIBS)

all: EventPro

run: EventPro
	./EventPro

clean:
	rm -f EventPro EventPro.exe
