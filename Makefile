CXX = g++
CXXFLAGS = -O2 -std=c++17 -Wall -Wextra
SOURCES = $(wildcard src/*.cpp)

ifeq ($(OS),Windows_NT)
TARGET = knapsack.exe
LDLIBS += -lpsapi
CLEAN_COMMAND = cmd /C if exist $(TARGET) del /Q $(TARGET)
else
TARGET = knapsack
CLEAN_COMMAND = rm -f $(TARGET)
endif

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SOURCES)
	$(CXX) $(CXXFLAGS) $(SOURCES) -o $@ $(LDLIBS)

clean:
	$(CLEAN_COMMAND)
