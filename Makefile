# Compiles the engine as a shared library and installs it. See README.md

override VERSION = 2.0.0
PREFIX ?= /usr/local
# To install in a temporary folder, for packages
DESTDIR ?=
# Empty to compile without the module of video, and without linking FFmpeg. Its headers are always needed
VIDEO ?= 1
# Folders with the headers of glm, GLFW, FFmpeg and nlohmann/json, if they are not in the system ones
DEPS ?=
# Folder that contains aabbtree/AABB.h. The engine only uses its AABB, so the one of the tests is enough
AABBTREE ?= tests/stubs
CXX ?= g++
CXXFLAGS ?= -O2
GL_LIBS ?= -lglfw -lGL
VIDEO_LIBS ?= -lavformat -lavcodec -lswscale -lavutil

# The engine is different with and without video
override O = build/engine$(if $(VIDEO),-video)
override SONAME = libOBDEngine.so.$(firstword $(subst ., ,$(VERSION)))
override LIB = $(O)/libOBDEngine.so.$(VERSION)

INCLUDES = -Iinclude -Iinclude/Graphics -Iinclude/ResourceManager -Iextras/include -I$(AABBTREE) -Itests/stubs $(addprefix -isystem ,$(DEPS))
# The programs that use the library need the same ones
DEFINES = -DGL_GLEXT_PROTOTYPES $(if $(VIDEO),-DUSEVIDEO)
ALL_CXXFLAGS = -std=c++11 -fPIC -w -MMD -MP $(DEFINES) $(INCLUDES) $(CXXFLAGS)
# stb_image is compiled both in the engine and in the terrain library
ALL_LDFLAGS = -shared -Wl,-soname,$(SONAME) -Wl,--allow-multiple-definition -Wl,--no-undefined -pthread $(LDFLAGS)

override SRC = $(wildcard src/*.cpp src/*/*.cpp extras/lib/ter-terrain/src/*.cpp)
override OBJ = $(SRC:%.cpp=$(O)/%.o)

override LIBDIR = $(DESTDIR)$(PREFIX)/lib
override INCLUDEDIR = $(DESTDIR)$(PREFIX)/include/OBDEngine
override SHAREDIR = $(DESTDIR)$(PREFIX)/share/OBDEngine
override SHADERSDIR = $(SHAREDIR)/shaders

# The folders are written in commands that delete: only absolute paths, without spaces, .. or characters of the shell
ifneq ($(filter install uninstall,$(MAKECMDGOALS)),)
override BAD = $(strip $(foreach c,.. * ? [ ] { } $$ ` " ' ; & | < > \ ~,$(findstring $c,$(DESTDIR)$(PREFIX))))
ifneq ($(words x$(PREFIX)x)$(words x$(DESTDIR)x)$(filter-out /%,$(PREFIX) $(DESTDIR))$(BAD),11)
$(error PREFIX and DESTDIR must be absolute paths without spaces, '..' or special characters)
endif
ifeq ($(PREFIX),)
$(error PREFIX is empty)
endif
endif

# What clean and uninstall delete, file by file: never a folder with something else inside
override BUILT = $(foreach d,build/engine build/engine-video,$(SRC:%.cpp=$(d)/%.o) $(SRC:%.cpp=$(d)/%.d) $(d)/$(notdir $(LIB)))
override INSTALLED = $(LIBDIR)/$(notdir $(LIB)) $(LIBDIR)/pkgconfig/OBDEngine.pc \
	$(patsubst include/%,$(INCLUDEDIR)/%,$(wildcard include/*.h include/Graphics/*.h include/ResourceManager/*.h)) \
	$(patsubst extras/include/%,$(INCLUDEDIR)/%,$(wildcard extras/include/ter-terrain/*.h)) \
	$(addprefix $(INCLUDEDIR)/aabbtree/,$(notdir $(wildcard $(AABBTREE)/aabbtree/*.h))) \
	$(patsubst tests/stubs/%,$(INCLUDEDIR)/%,$(wildcard tests/stubs/json/*.hpp)) \
	$(patsubst shaders/%,$(SHADERSDIR)/%,$(wildcard shaders/*.glsl))
# The inner ones first
override INSTALLED_DIRS = $(addprefix $(INCLUDEDIR)/,Graphics ResourceManager ter-terrain aabbtree json) $(INCLUDEDIR) $(SHADERSDIR) $(SHAREDIR)

.PHONY: all install uninstall clean

all: $(LIB)

$(LIB): $(OBJ)
	$(CXX) $^ -o $@ $(ALL_LDFLAGS) $(GL_LIBS) $(if $(VIDEO),$(VIDEO_LIBS))

$(O)/%.o: %.cpp
	@mkdir -p $(@D)
	$(CXX) $(ALL_CXXFLAGS) -c $< -o $@

# The headers of the engine include some dependencies that are not packages of the system
install: $(LIB)
	install -d $(LIBDIR)/pkgconfig $(addprefix $(INCLUDEDIR)/,Graphics ResourceManager ter-terrain aabbtree json) $(SHADERSDIR)
	install -m 755 $(LIB) $(LIBDIR)
	ln -sf $(notdir $(LIB)) $(LIBDIR)/$(SONAME)
	ln -sf $(SONAME) $(LIBDIR)/libOBDEngine.so
	install -m 644 include/*.h $(INCLUDEDIR)
	install -m 644 include/Graphics/*.h $(INCLUDEDIR)/Graphics
	install -m 644 include/ResourceManager/*.h $(INCLUDEDIR)/ResourceManager
	install -m 644 extras/include/ter-terrain/*.h $(INCLUDEDIR)/ter-terrain
	install -m 644 $(AABBTREE)/aabbtree/*.h $(INCLUDEDIR)/aabbtree
	install -m 644 tests/stubs/json/*.hpp $(INCLUDEDIR)/json
	install -m 644 shaders/*.glsl $(SHADERSDIR)
	@printf '%s\n' \
		'prefix=$(PREFIX)' \
		'libdir=$${prefix}/lib' \
		'includedir=$${prefix}/include/OBDEngine' \
		'shadersdir=$${prefix}/share/OBDEngine/shaders' \
		'' \
		'Name: OBDEngine' \
		'Description: 3D engine on OpenGL 3.3' \
		'Version: $(VERSION)' \
		'Cflags: -I$${includedir} $(strip $(DEFINES))' \
		'Libs: -L$${libdir} -Wl,-rpath,$${libdir} -lOBDEngine $(GL_LIBS)' \
		> $(LIBDIR)/pkgconfig/OBDEngine.pc
	@[ -n "$(DESTDIR)" ] || [ "$$(id -u)" -ne 0 ] || ldconfig

# Deletes only what install copies. A folder that is a link could lead to the sources, so it stops.
# The links of the library are deleted if they lead to this version
uninstall:
	@for d in $(INSTALLED_DIRS); do \
		if [ -L "$$d" ]; then echo "Error: $$d is a link: nothing deleted" >&2; exit 1; fi; \
	done; \
	if [ "$$(readlink $(LIBDIR)/$(SONAME))" = "$(notdir $(LIB))" ]; then \
		if [ "$$(readlink $(LIBDIR)/libOBDEngine.so)" = "$(SONAME)" ]; then rm -f -- $(LIBDIR)/libOBDEngine.so || exit 1; fi; \
		rm -f -- $(LIBDIR)/$(SONAME) || exit 1; \
	fi; \
	rm -f -- $(INSTALLED) || exit 1; \
	for d in $(INSTALLED_DIRS); do \
		[ ! -d "$$d" ] || rmdir -- "$$d" 2>/dev/null || echo "Kept, it has other files: $$d"; \
	done

# Deletes only what this Makefile compiles, and the folders that are left empty
clean:
	@for d in build build/engine build/engine-video; do \
		if [ -L "$$d" ]; then echo "Error: $$d is a link: nothing deleted" >&2; exit 1; fi; \
	done; \
	rm -f -- $(BUILT) || exit 1; \
	for d in build/engine build/engine-video; do \
		[ ! -d "$$d" ] || find "$$d" -depth -type d -empty -delete; \
	done; \
	[ ! -d build ] || rmdir build 2>/dev/null || echo "Kept, it has other files: build"

-include $(OBJ:.o=.d)
