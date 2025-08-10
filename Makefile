# Compiler and flags
CXX = g++
CXXFLAGS = -Wall -Wextra -std=c++17 -g

# Source and object files
SRCS = demo.cc lexer.cc inputbuf.cc compiler.cc
OBJS = $(SRCS:.cc=.o)

# Output binary name
TARGET = a.out

# Default rule
all: $(TARGET)

# Link object files into the final binary
$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJS)

# Compile each .cc file into a .o
%.o: %.cc
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Clean build artifacts
clean:
	rm -f $(OBJS) 
