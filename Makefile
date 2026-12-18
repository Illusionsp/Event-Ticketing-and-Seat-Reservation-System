# Builds EventPro. Usage:  make        (build)
#                          make run    (build and start)
#                          make clean  (delete the program)
CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra

EventPro: src/main.cpp src/app/*.h src/dsa/*.h
	$(CXX) $(CXXFLAGS) -o EventPro src/main.cpp

run: EventPro
	./EventPro

clean:
	rm -f EventPro EventPro.exe
