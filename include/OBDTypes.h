#ifndef OBDTYPES_H
#define OBDTYPES_H

// Use OpenGL 3.0+, but don't use GLU
#define GLFW_INCLUDE_GL3
#define GLFW_NO_GLU
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/mat4x4.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <vector>
#include <stack>
#include <queue>
#include <map>
#include <algorithm>
#include <functional>

#include <iostream>
#include <fstream>
#include <sstream>

#include <string>
#include <cstdint>
#include <cstddef>
#include <thread>

#include "OBDError.h"

extern "C" {
	#include <libavformat/avformat.h>
	#include <libavcodec/avcodec.h>
	#include <libavfilter/avfilter.h>
	#include <libavdevice/avdevice.h>
	#include <libswresample/swresample.h>
	#include <libswscale/swscale.h>
	#include <libavutil/avutil.h>
	#include <libavutil/imgutils.h>
	#include <sys/time.h>
}

// The first ones have the same place in the buffer as when they were the maximum, so the old copies of
// fragmentShader.glsl still work with them
#define FIRST_LIGHTS 10
#define MAX_LIGHTS 64
#define BUFFER_OFFSET(i) ((char *)NULL + (i))

typedef int32_t i32;
typedef uint32_t u32;
typedef float f32;

// Light data to use in shaders
struct glslLight {
    glm::vec4 position;
    glm::vec4 intensity;

	GLfloat ambientCoeficient;
	GLfloat attenuationCoeficient;
	
    i32 type;

	// Cosine of the angle until which a spot has all its light. It also completes the 16 bytes
	// that std140 rounds the size of each element of an array up to
	f32 innerCosine;
};
static_assert(sizeof(glslLight) == 48, "glslLight must match the array of LightBuffer");

inline bool operator==(const glslLight& l, const glslLight& r) { return (l.position == r.position && l.intensity == r.intensity && l.ambientCoeficient == r.ambientCoeficient && l.attenuationCoeficient == r.attenuationCoeficient) == 0; }

// Mesh data to use in shaders
struct glslMesh {
    GLuint VAO;
	u32 num_indices;

	// Box that contains every vertex, in the space of the model. Without it, the mesh is always drawn
	bool hasBounds = false;
	glm::vec3 aabbMin;
	glm::vec3 aabbMax;
};

// Material data to use in shaders
struct glslMaterial {
    glm::vec4 ambientColor;
    glm::vec4 diffuseColor;
    glm::vec4 specularColor;

	GLfloat shininess;

	GLfloat opacity = 1;

	// The block takes whole vectors
	GLfloat padding[2];
};
static_assert(sizeof(glslMaterial) == 64, "glslMaterial must match MaterialBuffer");

// Texture data to use in shaders
struct glslTexture {
    GLint diffuseTexture;
    GLint oclusionsTexture;
    GLint specularTexture;
    GLint alphaTexture;
};

// Line data to use in  raycasting
struct OBDLine {
    glm::vec3 start;
    glm::vec3 end;
};

// attribute indices
enum {
	VERTICES = 0,
	TEX_COORDS	
};

// uniform indices
enum {
	MVP_MATRIX = 0,
	FRAME_TEX
};

// app data structure
struct VideoData{
	AVFormatContext	*pFormatCtx;
	int				videoStream;
	AVCodecContext	*pCodecCtx;
	const AVCodec	*pCodec;
	AVFrame			*pFrame;
	AVFrame			*pFrameRGB;
	AVPacket		*packet;
	int				numBytes;
	uint8_t			*buffer;
	struct SwsContext *sws_ctx;
};

#endif