# Examples of the engine. See README.md

# Folders with the headers of glm, GLFW, FFmpeg and nlohmann/json, if they are not in the system ones
DEPS ?=
# Folder that contains aabbtree/AABB.h. The one of the tests is enough for the examples
AABBTREE ?= ../tests/stubs
# 1 to compile also the example with video, which needs the libraries of FFmpeg
VIDEO ?=
CXX ?= g++
GL_LIBS ?= -lglfw -lGL
VIDEO_LIBS ?= -lavformat -lavcodec -lswscale -lavutil

ROOT = ..
# The engine is different with and without video
B = build
O = $(B)/engine$(if $(VIDEO),-video)
INCLUDES = -I. -I$(ROOT)/include -I$(ROOT)/include/Graphics -I$(ROOT)/include/ResourceManager -I$(ROOT)/extras/include -I$(AABBTREE) -I$(ROOT)/tests/stubs $(addprefix -isystem ,$(DEPS))
CXXFLAGS = -std=c++11 -O2 -w -MMD -MP -DGL_GLEXT_PROTOTYPES $(if $(VIDEO),-DUSEVIDEO) $(INCLUDES)
# stb_image is compiled both in the engine and in the terrain library
LDFLAGS += -Wl,--allow-multiple-definition -pthread

SRC = $(wildcard $(ROOT)/src/*.cpp $(ROOT)/src/*/*.cpp) $(wildcard $(ROOT)/extras/lib/ter-terrain/src/*.cpp)
ENGINE = $(patsubst $(ROOT)/%.cpp,$(O)/%.o,$(SRC))
EXAMPLES = $(basename $(wildcard [0-9]*.cpp))
ifeq ($(VIDEO),)
EXAMPLES := $(filter-out %_video,$(EXAMPLES))
endif

.PHONY: all clean $(EXAMPLES)
.SECONDARY:

all: $(addprefix $(B)/,$(EXAMPLES))

# Compile and run one: make 01_hello
$(EXAMPLES): %: $(B)/%
	./$<

$(B)/%: $(O)/%.o $(ENGINE)
	$(CXX) $^ -o $@ $(LDFLAGS) $(GL_LIBS) $(if $(VIDEO),$(VIDEO_LIBS))

$(O)/%.o: $(ROOT)/%.cpp
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(O)/%.o: %.cpp
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -rf $(B)

-include $(shell find $(O) -name '*.d' 2>/dev/null)
