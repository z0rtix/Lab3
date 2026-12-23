CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Wpedantic -O2
TARGET = lab3

HEADERS = dynamic_array.hpp min_heap.hpp graph_storage.hpp directed_graph.hpp \
	graph_algorithms.hpp domain_types.hpp graph_generator.hpp \
	tests.hpp benchmark.hpp menu.hpp

OBJS = main.o menu.o tests.o benchmark.o

.PHONY: all run clean rebuild

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJS)

main.o: main.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -c main.cpp -o main.o

menu.o: menu.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -c menu.cpp -o menu.o

tests.o: tests.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -c tests.cpp -o tests.o

benchmark.o: benchmark.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -c benchmark.cpp -o benchmark.o

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(OBJS) $(TARGET)

rebuild: clean all
