// Fake OpenGL: draws nothing, but tracks objects, buffers and calls.
// Does not include the OpenGL headers on purpose, so most functions need no parameters.
#include <stdlib.h>
#include <string.h>

#include "gl.h"

#define MAX_NAMES 65536
#define LIGHT_AMOUNT_LOCATION 77
#define UNIFORM_BUFFER 0x8A11
#define UNPACK_ALIGNMENT 0x0CF5
#define SWIZZLE_RGBA 0x8E46

int gl_draws, gl_calls, gl_uploads, gl_errors, gl_light_amount;
int gl_tex_uploads, gl_tex_format, gl_tex_internal, gl_unpack = 4, gl_swizzle[4];
int gl_mipmaps_after_upload;
int gl_material_binds;
struct gl_draw gl_log[4096];

static unsigned program, vao;
static float camera[3];
static char alive[LIVE_KINDS][MAX_NAMES];
static unsigned last[LIVE_KINDS];
static struct { void *data; long size; } buffers[MAX_NAMES];
static unsigned uniform_buffer, bindings[16];

int gl_live(int kind) {
	int n = 0;
	for (int i = 0; i < MAX_NAMES; i++) n += alive[kind][i];
	return n;
}

const void *gl_uniform_buffer(int binding, long *size) {
	*size = buffers[bindings[binding]].size;
	return buffers[bindings[binding]].data;
}

void gl_reset(void) {
	gl_material_binds = gl_draws = gl_calls = gl_uploads = gl_tex_uploads = gl_tex_format = gl_tex_internal = 0;
	gl_mipmaps_after_upload = 0;
	gl_unpack = 4;
	memset(gl_swizzle, 0, sizeof(gl_swizzle));
}

static void generate(int kind, int n, unsigned *names) {
	while (n--) {
		*names = ++last[kind];
		if (*names >= MAX_NAMES) abort();
		alive[kind][*names++] = 1;
	}
}

static void delete(int kind, int n, const unsigned *names) {
	for (; n--; names++) {
		if (*names >= MAX_NAMES || !alive[kind][*names]) gl_errors++;
		else alive[kind][*names] = 0;
	}
}

// Objects
void glGenBuffers(int n, unsigned *p) { generate(LIVE_BUFFERS, n, p); }
void glGenVertexArrays(int n, unsigned *p) { generate(LIVE_VAOS, n, p); }
void glDeleteVertexArrays(int n, const unsigned *p) { delete(LIVE_VAOS, n, p); }
void glGenTextures(int n, unsigned *p) { generate(LIVE_TEXTURES, n, p); }
void glDeleteTextures(int n, const unsigned *p) { delete(LIVE_TEXTURES, n, p); }
unsigned glCreateProgram(void) { unsigned i; generate(LIVE_PROGRAMS, 1, &i); return i; }
void glDeleteProgram(unsigned i) { delete(LIVE_PROGRAMS, 1, &i); }
unsigned glCreateShader(unsigned type) { unsigned i; generate(LIVE_SHADERS, 1, &i); return i; }
void glDeleteShader(unsigned i) { delete(LIVE_SHADERS, 1, &i); }
void glDeleteBuffers(int n, const unsigned *p) {
	delete(LIVE_BUFFERS, n, p);
	for (int i = 0; i < n; i++) {
		if (p[i] >= MAX_NAMES) continue;
		free(buffers[p[i]].data);
		buffers[p[i]].data = 0;
		buffers[p[i]].size = 0;
	}
}

// Uniform buffers keep their contents
void glBindBuffer(unsigned target, unsigned b) {
	gl_calls++;
	if (target == UNIFORM_BUFFER) uniform_buffer = b;
}
void glBindBufferBase(unsigned target, unsigned i, unsigned b) {
	gl_calls++;
	uniform_buffer = bindings[i] = b;
	gl_material_binds += i == 2;
}
void glBufferData(unsigned target, long size, const void *data, unsigned usage) {
	if (target != UNIFORM_BUFFER) return;
	free(buffers[uniform_buffer].data);
	buffers[uniform_buffer].data = calloc(1, size);
	buffers[uniform_buffer].size = size;
	if (data) memcpy(buffers[uniform_buffer].data, data, size);
}
void glBufferSubData(unsigned target, long offset, long size, const void *data) {
	gl_calls++;
	gl_uploads++;
	if (target != UNIFORM_BUFFER) return;
	if (offset + size > buffers[uniform_buffer].size) gl_errors++;
	else memcpy((char*) buffers[uniform_buffer].data + offset, data, size);
}

// Shaders always compile. Only lightAmount and the matrices nobody uses have their own location
void glGetShaderiv(unsigned s, unsigned what, int *p) { *p = 0; }
void glGetProgramiv(unsigned p, unsigned what, int *v) { *v = 0; }
int glGetUniformLocation(unsigned program, const char *name) {
	if (!strcmp(name, "lightAmount")) return LIGHT_AMOUNT_LOCATION;
	if (!strcmp(name, "M") || !strcmp(name, "V") || !strcmp(name, "P")) return -1;
	return 5;
}
unsigned glGetUniformBlockIndex(unsigned program, const char *name) { return 0; }
// The engine only uses it for the position of the camera
void glUniform3fv(int location, int n, const float *v) { gl_calls++; memcpy(camera, v, sizeof(camera)); }
void glUniform1i(int location, int v) {
	gl_calls++;
	if (location == LIGHT_AMOUNT_LOCATION) gl_light_amount = v;
}

// Textures
void glPixelStorei(unsigned what, int v) { if (what == UNPACK_ALIGNMENT) gl_unpack = v; }
void glTexParameteriv(unsigned target, unsigned what, const int *v) {
	if (what == SWIZZLE_RGBA) memcpy(gl_swizzle, v, sizeof(gl_swizzle));
}
void glTexImage2D(unsigned target, int level, int internal, int w, int h, int border, unsigned format, unsigned type, const void *data) {
	gl_tex_uploads++;
	gl_tex_internal = internal;
	gl_tex_format = format;
	gl_mipmaps_after_upload = 0;
}
void glGenerateMipmap(unsigned target) { gl_mipmaps_after_upload = 1; }

// Drawing
void glBindVertexArray(unsigned v) { gl_calls++; vao = v; }
void glUseProgram(unsigned p) { gl_calls++; program = p; }
void glDrawElements(void) {
	struct gl_draw d = {program, vao, gl_light_amount};
	memcpy(d.camera, camera, sizeof(camera));
	// The diffuse color is the second vec4 of the material
	if (buffers[bindings[2]].size >= 32) memcpy(d.diffuse, (char*) buffers[bindings[2]].data + 16, 16);
	if (gl_draws < 4096) gl_log[gl_draws] = d;
	gl_calls++;
	gl_draws++;
}
void glDrawArrays(void) { gl_calls++; gl_draws++; }

#define COUNTED(name) void name(void) { gl_calls++; }
COUNTED(glActiveTexture)
COUNTED(glBindTexture)
COUNTED(glDepthMask)
COUNTED(glUniform1f)
COUNTED(glUniform2f)
COUNTED(glUniform3f)
COUNTED(glUniform4f)
COUNTED(glUniformMatrix4fv)

#define IGNORED(name) void name(void) {}
IGNORED(glAttachShader)
IGNORED(glBlendFunc)
IGNORED(glClear)
IGNORED(glClearColor)
IGNORED(glCompileShader)
IGNORED(glCullFace)
IGNORED(glDepthFunc)
IGNORED(glDetachShader)
IGNORED(glDisableVertexAttribArray)
IGNORED(glEnable)
IGNORED(glEnableVertexAttribArray)
IGNORED(glGetProgramInfoLog)
IGNORED(glGetShaderInfoLog)
IGNORED(glLinkProgram)
IGNORED(glPolygonMode)
IGNORED(glShaderSource)
IGNORED(glTexParameteri)
IGNORED(glTexSubImage2D)
IGNORED(glUniformBlockBinding)
IGNORED(glVertexAttribPointer)
