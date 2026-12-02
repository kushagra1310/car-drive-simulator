# ---------------------------------------------------------------------------
# Car Drive Simulator
#   make            build ./game
#   make run        build and launch
#   make clean      remove build output
# ---------------------------------------------------------------------------

CXX      ?= g++
CC       ?= gcc
TARGET   := game
BUILD    := build

INCLUDES := -Isrc -Ithird_party -Ithird_party/glad/include -Ithird_party/imgui
CXXSTD   := -std=c++17
OPT      := -O2 -g

# Our own code gets the full warning set; vendored code is compiled quietly.
CXXFLAGS     := $(CXXSTD) $(OPT) $(INCLUDES) -Wall -Wextra -MMD -MP
VENDORFLAGS  := $(CXXSTD) $(OPT) $(INCLUDES) -MMD -MP
CFLAGS       := $(OPT) -Ithird_party/glad/include -MMD -MP

LIBS := -lglfw -lGL

SRC_CXX    := $(shell find src -name '*.cpp')
VENDOR_CXX := third_party/imgui/imgui.cpp \
              third_party/imgui/imgui_draw.cpp \
              third_party/imgui/imgui_tables.cpp \
              third_party/imgui/imgui_widgets.cpp \
              third_party/imgui/imgui_impl_glfw.cpp \
              third_party/imgui/imgui_impl_opengl3.cpp
VENDOR_C   := third_party/glad/src/glad.c

OBJS := $(SRC_CXX:%.cpp=$(BUILD)/%.o) \
        $(VENDOR_CXX:%.cpp=$(BUILD)/%.o) \
        $(VENDOR_C:%.c=$(BUILD)/%.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) -o $@ $^ $(LIBS)

$(BUILD)/src/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD)/third_party/%.o: third_party/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(VENDORFLAGS) -c $< -o $@

$(BUILD)/third_party/%.o: third_party/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf $(BUILD) $(TARGET)

-include $(OBJS:.o=.d)

.PHONY: all run clean
