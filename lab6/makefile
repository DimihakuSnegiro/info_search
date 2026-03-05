CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall
TARGET = make_index
SRC = make_index.cpp index.cpp ../lab3-5/tokenizer.cpp ../lab3-5/stemming.cpp
OBJ = $(SRC:.cpp=.o)

$(TARGET): $(OBJ)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJ)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(TARGET)