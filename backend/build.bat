@echo off
REM Windows build (MinGW g++). Run this file, then run bloodbank.exe
g++ -std=c++17 -O2 -Iinclude src/main.cpp -o bloodbank.exe -lws2_32 -lwsock32
if errorlevel 1 (
  echo.
  echo BUILD FAILED - upar wala error mujhe bhejein
  exit /b 1
)
echo Build OK. Starting server...
bloodbank.exe
