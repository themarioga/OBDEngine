#include "TShaderSwapper.h"

TShaderSwapper::TShaderSwapper(GLuint p) {
	programID = p;
}

TShaderSwapper::~TShaderSwapper() {

}

void TShaderSwapper::beginDraw() {
	cache.flushMeshes();
	// The program that starts now shares the buffer of lights
	cache.uploadLights();
	cache.enterShader(programID);
}

void TShaderSwapper::endDraw() {
	// Lights inside that no mesh needed yet
	cache.uploadLights();
	cache.leaveShader();
}

void TShaderSwapper::setProgramID(GLuint p) {
	programID = p;
}

GLuint TShaderSwapper::getProgramID() {
	return programID;
}