#include "TCache.h"
#include "TMesh.h"

TCache::TCache() {
    for (i32 i = 0; i < (i32)OBDEnums::OpenGLIDs::PARAMS; i++) {
        parameterIDs.push_back(0);
    }
    lights = new std::vector<glslLight>();
	matrixStack.push(glm::mat4(1.0f));
	lightsID = 0;
	lightsUsers = 0;
	lightsPending = false;
	frustumCulling = true;
	shaderSwaps = 0;
	meshSorting = true;
	drawingFrame = false;
}

TCache::~TCache() {
    lights->clear();
    delete lights;
    lights = nullptr;
}

std::vector<GLuint> TCache::generateAllIDs(GLuint programID) {
    GLuint paramIDs[OBDEnums::OpenGLIDs::PARAMS];

	// Get a handle for our "MVP" uniform
    paramIDs[OBDEnums::OpenGLIDs::MATRIX_PROJECTION] = glGetUniformLocation(programID, "P");
	paramIDs[OBDEnums::OpenGLIDs::MATRIX_VIEW] = glGetUniformLocation(programID, "V");
	paramIDs[OBDEnums::OpenGLIDs::MATRIX_MODEL] = glGetUniformLocation(programID, "M");
	paramIDs[OBDEnums::OpenGLIDs::MATRIX_MV] = glGetUniformLocation(programID, "MV");
	paramIDs[OBDEnums::OpenGLIDs::MATRIX_MVP] = glGetUniformLocation(programID, "MVP");

	paramIDs[OBDEnums::OpenGLIDs::BUFFER_LIGHT] = glGetUniformBlockIndex(programID, "LightBuffer");
	paramIDs[OBDEnums::OpenGLIDs::BUFFER_MATERIAL] = glGetUniformBlockIndex(programID, "MaterialBuffer");
	paramIDs[OBDEnums::OpenGLIDs::BUFFER_TEXTURE] = glGetUniformBlockIndex(programID, "TextureBuffer");

	glUniformBlockBinding(programID, paramIDs[OBDEnums::OpenGLIDs::BUFFER_LIGHT], 1);
	glUniformBlockBinding(programID, paramIDs[OBDEnums::OpenGLIDs::BUFFER_MATERIAL], 2);
	glUniformBlockBinding(programID, paramIDs[OBDEnums::OpenGLIDs::BUFFER_TEXTURE], 3);

	paramIDs[OBDEnums::OpenGLIDs::LIGHT_AMOUNT] = glGetUniformLocation(programID, "lightAmount");
	paramIDs[OBDEnums::OpenGLIDs::CAMERA_POSITION] = glGetUniformLocation(programID, "cameraPosition");

	paramIDs[OBDEnums::OpenGLIDs::SAMPLER_DIFFUSE] = glGetUniformLocation(programID, "textureDiffuse");
    paramIDs[OBDEnums::OpenGLIDs::SAMPLER_OCLUSIONS] = glGetUniformLocation(programID, "textureOclusions");
	paramIDs[OBDEnums::OpenGLIDs::SAMPLER_SPECULAR] = glGetUniformLocation(programID, "textureSpecular");
	paramIDs[OBDEnums::OpenGLIDs::SAMPLER_ALPHA] = glGetUniformLocation(programID, "textureAlpha");

	// Lights, in a single buffer for every program
	if (lightsUsers == 0) {
		glGenBuffers(1, &lightsID);
		glBindBuffer(GL_UNIFORM_BUFFER, lightsID);
		glBufferData(GL_UNIFORM_BUFFER, sizeof(glslLight) * MAX_LIGHTS, 0, GL_DYNAMIC_DRAW);
		glBindBuffer(GL_UNIFORM_BUFFER, 0);
	}
	lightsUsers++;

    return std::vector<GLuint>(paramIDs, paramIDs + OBDEnums::OpenGLIDs::PARAMS);
}

void TCache::releaseLightsBuffer() {
	lightsUsers--;
	if (lightsUsers == 0) {
		glDeleteBuffers(1, &lightsID);
		lightsID = 0;
	}
}

void TCache::setAllIDs(std::vector<GLuint> v) {
    parameterIDs = v;
}

void TCache::setID(OBDEnums::OpenGLIDs s, GLuint i) {
    parameterIDs[(i32)s] = i;
}

GLuint TCache::getID(OBDEnums::OpenGLIDs s) {
    return parameterIDs[(i32)s];
}

void TCache::setViewMatrix(glm::mat4 m) {
    viewMatrix = m;
    viewProjectionMatrix = projectionMatrix * viewMatrix;
}

glm::mat4 *TCache::getViewMatrix() {
    return &viewMatrix;
}

void TCache::setProjectionMatrix(glm::mat4 m) {
    projectionMatrix = m;
    viewProjectionMatrix = projectionMatrix * viewMatrix;
}

glm::mat4 *TCache::getProjectionMatrix() {
    return &projectionMatrix;
}

const glm::mat4 &TCache::getViewProjectionMatrix() {
    return viewProjectionMatrix;
}

void TCache::setCameraPosition(glm::vec3 m) {
    cameraPosition = m;
}

glm::vec3 TCache::getCameraPosition() {
    return cameraPosition;
}

GLuint TCache::getLightsBuffer(){
	return lightsID;
}

std::vector<glslLight> *TCache::getLights() {
    return lights;
}

void TCache::addLight(const glslLight &l) {
	lights->push_back(l);
	lightsPending = true;
}

void TCache::uploadLights() {
	if (!lightsPending) return;
	lightsPending = false;

	// The buffer has room for MAX_LIGHTS: the rest are ignored
	i32 lightNumber = std::min((i32) lights->size(), (i32) MAX_LIGHTS);
	if (lightNumber == 0) return;

	glUniform1i(getID(OBDEnums::OpenGLIDs::LIGHT_AMOUNT), lightNumber);
	glBindBuffer(GL_UNIFORM_BUFFER, lightsID);
	glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(glslLight) * lightNumber, lights->data());
	glBindBufferBase(GL_UNIFORM_BUFFER, 1, lightsID);
}

void TCache::setFrustumCulling(bool f) {
	frustumCulling = f;
}

bool TCache::getFrustumCulling() {
	return frustumCulling;
}

void TCache::enterShader() {
	shaderSwaps++;
}

void TCache::leaveShader() {
	shaderSwaps--;
}

void TCache::setMeshSorting(bool s) {
	meshSorting = s;
}

bool TCache::getMeshSorting() {
	return meshSorting;
}

void TCache::beginFrame() {
	drawingFrame = true;
}

void TCache::endFrame() {
	flushMeshes();
	drawingFrame = false;
	lights->clear();
}

bool TCache::canQueue() {
	return meshSorting && drawingFrame && shaderSwaps == 0;
}

void TCache::queueMesh(TMesh *m) {
	QueuedMesh q = {m->getSortKey(), (u32) meshQueue.size(), m};
	meshQueue.push_back(q);
}

void TCache::flushMeshes() {
	if (meshQueue.empty()) return;

	std::sort(meshQueue.begin(), meshQueue.end(), [](const QueuedMesh &a, const QueuedMesh &b) {
		return a.key != b.key ? a.key < b.key : a.order < b.order;
	});

	const TMesh *previous = nullptr;
	for (std::vector<QueuedMesh>::iterator it = meshQueue.begin(); it != meshQueue.end(); ++it) {
		it->mesh->draw(previous);
		previous = it->mesh;
	}
	glBindVertexArray(0);
	meshQueue.clear();
}

bool TCache::canCull() {
	return frustumCulling && shaderSwaps == 0;
}

std::stack<glm::mat4>& TCache::getMatrixStack() {
    return matrixStack;
}

void TCache::setScreenSize(glm::vec2 s){
	screenSize = s;
}

glm::vec2 TCache::getScreenSize(){
	return screenSize;
}