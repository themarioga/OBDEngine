// What the fake OpenGL in gl.c remembers
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

enum { LIVE_BUFFERS, LIVE_VAOS, LIVE_TEXTURES, LIVE_PROGRAMS, LIVE_SHADERS, LIVE_KINDS };

extern int gl_draws;            // Draw calls
extern int gl_calls;            // Calls made while drawing: state changes, uploads and draws
extern int gl_program_uses;     // glUseProgram
extern int gl_uploads;          // glBufferSubData
extern int gl_errors;           // Deleted objects that did not exist, uploads out of bounds
extern int gl_light_amount;     // Last value of the uniform lightAmount, in any program

extern int gl_tex_uploads, gl_tex_format, gl_tex_internal, gl_unpack, gl_swizzle[4];
extern int gl_mipmaps_after_upload;

// State of each draw call
struct gl_draw { unsigned program, vao; int lights; // Of its program
	 float diffuse[4], camera[3], model[16];
	 int first, count; // Only of glDrawArrays, without the rest
	 };
extern struct gl_draw gl_log[4096];
extern int gl_material_binds;
extern int gl_block_size;       // Of the uniform blocks of the new programs
extern int gl_instancing;       // Whether the new programs have the attribute instanceModel
extern int gl_info_log;         // Length of the messages of the compiler, which are only warnings
extern int gl_viewport[4];
extern float gl_matrix[16];     // Last one sent as a uniform
extern int gl_broken;           // Which shaders do not compile (1) or link (2)
extern int gl_objects;          // Meshes drawn: more than gl_draws if there are instances

int gl_enabled(void);           // Columns of instanceModel left enabled in any VAO
int gl_live(int kind);
const void *gl_uniform_buffer(int binding, long *size);
void gl_reset(void);

#ifdef __cplusplus
}
#endif
