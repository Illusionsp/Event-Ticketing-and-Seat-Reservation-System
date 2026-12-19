#!/bin/sh
# Linux: compiles the C++17 X11 GUI and starts it.
g++ -std=c++17 -O2 -Wall -Wextra -I. -o EventPro ui/gui.cpp -lX11 && ./EventPro
