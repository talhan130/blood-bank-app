CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Iinclude
# Windows (MinGW) needs the socket libraries, Linux/Mac need -pthread
ifeq ($(OS),Windows_NT)
  LDFLAGS = -lws2_32 -lwsock32
  TARGET = bloodbank.exe
else
  LDFLAGS = -pthread
  TARGET = bloodbank
endif

$(TARGET): src/main.cpp include/*.h
	$(CXX) $(CXXFLAGS) src/main.cpp -o $(TARGET) $(LDFLAGS)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f bloodbank bloodbank.exe data.json
