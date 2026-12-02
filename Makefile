# compiler settings
CXX = g++
CC = gcc
CXXFLAGS = -Iglad/include -I. -Iimgui -Wall -g
CFLAGS = -Iglad/include -Wall -g

# libraries to link
LIBS = -lglfw -lGL

# name of the final executable
TARGET = game

# List of C++ source files
CXX_SOURCES = game.cpp \
              imgui/imgui.cpp \
              imgui/imgui_draw.cpp \
              imgui/imgui_tables.cpp \
              imgui/imgui_widgets.cpp \
              imgui/imgui_impl_glfw.cpp \
              imgui/imgui_impl_opengl3.cpp

C_SOURCES = glad/src/glad.c

CXX_OBJECTS = $(CXX_SOURCES:.cpp=.o)
C_OBJECTS = $(C_SOURCES:.c=.o)
ALL_OBJECTS = $(CXX_OBJECTS) $(C_OBJECTS)

# the default rule when you just type 'make'
all: $(TARGET)

# linking the final executable
$(TARGET): $(ALL_OBJECTS)
	$(CXX) -o $@ $^ $(LIBS)

# compiling C++ files into object files
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# compiling C files into object files
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# rule to clean up the workspace
clean:
	rm -f $(ALL_OBJECTS) $(TARGET)

# tell Make that 'all' and 'clean' aren't actual files
.PHONY: all clean
