#include "TShaderSwapper.h"

TShaderSwapper::TShaderSwapper(GLuint p) {
	programID = p;
}

TShaderSwapper::~TShaderSwapper() {

}

void TShaderSwapper::beginDraw() {
	cache.flushMeshes();
	// Pending lights belong to the program in use until now
	cache.uploadLights();
	cache.enterShader(programID);
}

void TShaderSwapper::endDraw() {
	cache.leaveShader();
}

void TShaderSwapper::setProgramID(GLuint p) {
	programID = p;
}

GLuint TShaderSwapper::getProgramID() {
	return programID;
}