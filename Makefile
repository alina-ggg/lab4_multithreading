CXX = g++
CXXFLAGS = -std=c++20 -O2 -Wall -Wextra -Wpedantic -pthread
SOURCES = main.cpp race.cpp domino.cpp banker.cpp
HEADERS = race.h domino.h banker.h common.h
THREADS ?= 4
SYMBOLS ?= 1000

lab4: $(SOURCES) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(SOURCES) -o lab4

.PHONY: test clean stopwatch benchmarkdotnet benchmark
.NOTPARALLEL: benchmark
test: lab4
	./lab4 --test

liblr4race.so: race.cpp race.h common.h
	$(CXX) $(CXXFLAGS) -fPIC -shared race.cpp -o liblr4race.so

stopwatch: liblr4race.so
	cd benchmark && LD_LIBRARY_PATH="$(CURDIR):$$LD_LIBRARY_PATH" LR4_THREADS=$(THREADS) LR4_SYMBOLS=$(SYMBOLS) dotnet run -c Release -- stopwatch

benchmarkdotnet: liblr4race.so
	cd benchmark && LD_LIBRARY_PATH="$(CURDIR):$$LD_LIBRARY_PATH" LR4_THREADS=$(THREADS) LR4_SYMBOLS=$(SYMBOLS) dotnet run -c Release -- benchmark

benchmark: stopwatch benchmarkdotnet

clean:
	rm -f lab4 liblr4race.so
