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
int gl_material_binds, gl_instancing, gl_objects;
struct gl_draw gl_log[4096];

static unsigned program, vao;
static int light_amounts[MAX_NAMES]; // By program
static float camera[3], constant_model[16];
#define ARRAY_BUFFER 0x8892
#define INSTANCE_LOCATION 3
static unsigned array_buffer;
static struct { unsigned buffer; long offset; char enabled; } columns[MAX_NAMES][4]; // By VAO
int gl_enabled(void) { int n = 0; for (int v = 0; v < MAX_NAMES; v++) for (int i = 0; i < 4; i++) n += columns[v][i].enabled; return n; }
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

int gl_program_uses;
void gl_reset(void) {
	gl_program_uses = gl_objects = gl_material_binds = gl_draws = gl_calls = gl_uploads = gl_tex_uploads = gl_tex_format = gl_tex_internal = 0;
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
	if (target == ARRAY_BUFFER) array_buffer = b;
}
void glBindBufferBase(unsigned target, unsigned i, unsigned b) {
	gl_calls++;
	uniform_buffer = bindings[i] = b;
	gl_material_binds += i == 2;
}
void glBufferData(unsigned target, long size, const void *data, unsigned usage) {
	if (target != UNIFORM_BUFFER && target != ARRAY_BUFFER) return;
	unsigned b = target == UNIFORM_BUFFER ? uniform_buffer : array_buffer;
	free(buffers[b].data);
	buffers[b].data = calloc(1, size);
	buffers[b].size = size;
	if (data) memcpy(buffers[b].data, data, size);
}
void glBufferSubData(unsigned target, long offset, long size, const void *data) {
	gl_calls++;
	gl_uploads++;
	if (target != UNIFORM_BUFFER) return;
	if (offset + size > buffers[uniform_buffer].size) gl_errors++;
	else memcpy((char*) buffers[uniform_buffer].data + offset, data, size);
}

// Shaders compile unless gl_broken. Only lightAmount and the matrices nobody uses have their own location
// 0x8B84 is GL_INFO_LOG_LENGTH; the rest, the result of compiling and linking
int gl_info_log, gl_broken;
void glGetShaderiv(unsigned s, unsigned what, int *p) { *p = what == 0x8B84 ? gl_info_log : gl_broken != 1; }
void glGetProgramiv(unsigned p, unsigned what, int *v) { *v = what == 0x8B84 ? gl_info_log : gl_broken != 2; }
int glGetUniformLocation(unsigned program, const char *name) {
	if (!strcmp(name, "lightAmount")) return LIGHT_AMOUNT_LOCATION;
	if (gl_instancing) return !strcmp(name, "M") || !strcmp(name, "MV") || !strcmp(name, "MVP") ? -1 : 5;
	if (!strcmp(name, "M") || !strcmp(name, "V") || !strcmp(name, "P")) return -1;
	return 5;
}
int glGetAttribLocation(unsigned program, const char *name) { return gl_instancing ? INSTANCE_LOCATION : -1; }
int gl_block_size = 64 * 64;
void glGetActiveUniformBlockiv(unsigned program, unsigned block, unsigned what, int *v) { *v = gl_block_size; }
unsigned glGetUniformBlockIndex(unsigned program, const char *name) { return 0; }
// The engine only uses it for the position of the camera
void glUniform3fv(int location, int n, const float *v) { gl_calls++; memcpy(camera, v, sizeof(camera)); }
void glUniform1i(int location, int v) {
	gl_calls++;
	if (location == LIGHT_AMOUNT_LOCATION) gl_light_amount = light_amounts[program] = v;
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
void glUseProgram(unsigned p) { gl_calls++; gl_program_uses++; program = p; }
void glDrawElements(void) {
	struct gl_draw d = {program, vao, light_amounts[program]};
	memcpy(d.camera, camera, sizeof(camera));
	// The diffuse color is the second vec4 of the material
	if (buffers[bindings[2]].size >= 32) memcpy(d.diffuse, (char*) buffers[bindings[2]].data + 16, 16);
	memcpy(d.model, constant_model, sizeof(constant_model));
	if (gl_objects < 4096) gl_log[gl_objects] = d;
	gl_objects++;
	gl_calls++;
	gl_draws++;
}
void glVertexAttrib4fv(unsigned i, const float *v) { gl_calls++; memcpy(constant_model + 4 * (i - INSTANCE_LOCATION), v, 16); }
void glEnableVertexAttribArray(unsigned i) { gl_calls++; if (i >= INSTANCE_LOCATION) columns[vao][i - INSTANCE_LOCATION].enabled = 1; }
void glDisableVertexAttribArray(unsigned i) { gl_calls++; if (i >= INSTANCE_LOCATION) columns[vao][i - INSTANCE_LOCATION].enabled = 0; }
void glVertexAttribPointer(unsigned i, int n, unsigned type, unsigned char normalized, int stride, const void *offset) {
	gl_calls++;
	if (i < INSTANCE_LOCATION) return;
	columns[vao][i - INSTANCE_LOCATION].buffer = array_buffer;
	columns[vao][i - INSTANCE_LOCATION].offset = (long) offset;
}
void glVertexAttribDivisor(unsigned i, unsigned n) { gl_calls++; }
// One entry of the log for each copy, with its own matrix
void glDrawElementsInstanced(unsigned mode, int count, unsigned type, const void *offset, int instances) {
	int first = gl_objects;
	for (int k = 0; k < instances; k++) {
		glDrawElements();
		for (int i = 0; i < 4; i++) {
			long at = columns[vao][i].offset + k * 64;
			if (!columns[vao][i].enabled || at + 16 > buffers[columns[vao][i].buffer].size) { gl_errors++; continue; }
			if (first + k < 4096) memcpy(gl_log[first + k].model + 4 * i, (char*) buffers[columns[vao][i].buffer].data + at, 16);
		}
	}
	gl_draws -= instances - 1;
	gl_calls -= instances - 1;
}
void glDrawArrays(unsigned mode, int first, int count) {
	struct gl_draw d = {program, vao, light_amounts[program]};
	d.first = first;
	d.count = count;
	if (gl_objects < 4096) gl_log[gl_objects] = d;
	gl_objects++;
	gl_calls++;
	gl_draws++;
}

#define COUNTED(name) void name(void) { gl_calls++; }
COUNTED(glActiveTexture)
COUNTED(glBindTexture)
COUNTED(glDepthMask)
COUNTED(glUniform1f)
COUNTED(glUniform2f)
COUNTED(glUniform3f)
COUNTED(glUniform4f)
float gl_matrix[16];
void glUniformMatrix4fv(int location, int n, unsigned char transpose, const float *v) { gl_calls++; memcpy(gl_matrix, v, sizeof(gl_matrix)); }

#define IGNORED(name) void name(void) {}
IGNORED(glAttachShader)
IGNORED(glBlendFunc)
IGNORED(glClear)
int gl_viewport[4];
void glViewport(int x, int y, int w, int h) { gl_viewport[0] = x; gl_viewport[1] = y; gl_viewport[2] = w; gl_viewport[3] = h; }
IGNORED(glClearColor)
IGNORED(glCompileShader)
IGNORED(glCullFace)
IGNORED(glDepthFunc)
IGNORED(glDetachShader)
IGNORED(glEnable)
IGNORED(glGetProgramInfoLog)
IGNORED(glGetShaderInfoLog)
IGNORED(glLinkProgram)
IGNORED(glPolygonMode)
IGNORED(glShaderSource)
IGNORED(glTexParameteri)
IGNORED(glTexSubImage2D)
IGNORED(glUniformBlockBinding)
