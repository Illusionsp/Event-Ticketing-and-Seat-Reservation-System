@echo off
rem Windows (MinGW g++): compiles the project and starts it.
g++ -std=c++17 -Wall -Wextra -o EventPro.exe src/main.cpp
if errorlevel 1 (pause & exit /b 1)
EventPro.exe
