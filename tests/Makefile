# Tests of the engine. See README.md

# Folders with the headers of glm, GLFW, FFmpeg and nlohmann/json, if they are not in the system ones
DEPS ?=
CXX ?= g++
CC ?= gcc
JOBS ?= $(shell nproc)
# Real OpenGL, by file name because the development packages are not needed
GL_LIBS ?= -l:libGL.so.1 -l:libEGL.so.1

ROOT = ..
B = build
INCLUDES = -Istubs -I. -I$(ROOT)/include -I$(ROOT)/include/Graphics -I$(ROOT)/include/ResourceManager -I$(ROOT)/extras/include $(addprefix -isystem ,$(DEPS))
CXXFLAGS = -std=c++11 -g -w -MMD -MP -DGL_GLEXT_PROTOTYPES $(INCLUDES)
# stb_image is compiled both in the engine and in the terrain library
LDFLAGS = -Wl,--allow-multiple-definition -pthread

SRC = $(wildcard $(ROOT)/src/*.cpp $(ROOT)/src/*/*.cpp) $(wildcard $(ROOT)/extras/lib/ter-terrain/src/*.cpp)
NAMES = $(patsubst $(ROOT)/%.cpp,%.o,$(SRC))
# Fake OpenGL and FFmpeg, with AddressSanitizer
FAKE = $(addprefix $(B)/fake/,$(NAMES))
# Real OpenGL, optimized and without video
REAL = $(addprefix $(B)/real/,$(NAMES))

.PHONY: all test unit image obj bench reference clean

all: $(B)/unit $(B)/image $(B)/obj $(B)/bench

test: unit image obj

unit: $(B)/unit
	@./$(B)/unit --list | xargs -P$(JOBS) -I{} ./run.sh $(B)/unit {}

image: $(B)/image
	@./$(B)/image --list | xargs -P$(JOBS) -I{} ./run.sh $(B)/image {}

obj: $(B)/obj
	@./$(B)/obj > $(B)/obj.txt && diff -u reference/obj.txt $(B)/obj.txt && echo "ok   obj"

# One after another: they measure time
bench: $(B)/bench
	@for n in 70 140 200 250; do ./$(B)/bench obj $$n; done
	@for n in 100 1000 5000; do ./$(B)/bench frame $$n $(BENCH_FLAGS); done

# Only when the output has to change
reference: $(B)/image $(B)/obj
	@./$(B)/image --list | grep -v :old | xargs -P$(JOBS) -I{} ./$(B)/image {} --update
	@./$(B)/obj > reference/obj.txt

$(B)/unit: $(FAKE) $(B)/fake/unit.o $(B)/fake/gl.o $(B)/fake/ffmpeg.o
	$(CXX) -fsanitize=address $^ -o $@ $(LDFLAGS)

$(B)/image: $(REAL) $(B)/real/image.o
	$(CXX) $^ -o $@ $(LDFLAGS) $(GL_LIBS)

$(B)/bench: $(REAL) $(B)/real/bench.o
	$(CXX) $^ -o $@ $(LDFLAGS) $(GL_LIBS)

$(B)/obj: $(B)/real/obj.o
	$(CXX) $^ -o $@

$(B)/fake/gl.o: fake/gl.c fake/gl.h
	@mkdir -p $(@D)
	$(CC) -w -g -c $< -o $@

$(B)/fake/ffmpeg.o: fake/ffmpeg.cpp
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(B)/fake/%.o: $(ROOT)/%.cpp
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -fsanitize=address -DUSEVIDEO -c $< -o $@

$(B)/real/%.o: $(ROOT)/%.cpp
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -O2 -c $< -o $@

$(B)/fake/%.o: %.cpp
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -fsanitize=address -DUSEVIDEO -c $< -o $@

$(B)/real/%.o: %.cpp
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -O2 -c $< -o $@

clean:
	rm -rf $(B)

-include $(shell find $(B) -name '*.d' 2>/dev/null)
