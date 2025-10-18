CXX      := g++
CXXFLAGS := -O2 -std=c++11 -isystem benchmark/include
LDFLAGS  := -Lbenchmark/build/src -Wl,-rpath,$(PWD)/benchmark/build/src
LDLIBS   := -lbenchmark -lpthread

TARGET   := primalityTest
SRC      := primalityTest.cpp
OBJ      := $(SRC:.cpp=.o)

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CXX) $(OBJ) $(LDFLAGS) $(LDLIBS) -o $@

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(TARGET)

run: $(TARGET)
	./$(TARGET)
