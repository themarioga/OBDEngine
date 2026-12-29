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
	instancesID = 0;
	minInstances = 4;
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

	paramIDs[OBDEnums::OpenGLIDs::INSTANCE_MODEL] = glGetAttribLocation(programID, "instanceModel");
	paramIDs[OBDEnums::OpenGLIDs::CURRENT_PROGRAM_ID] = programID;

	// Lights, in a single buffer for every program
	if (lightsUsers == 0) {
		glGenBuffers(1, &lightsID);
		glBindBuffer(GL_UNIFORM_BUFFER, lightsID);
		glBufferData(GL_UNIFORM_BUFFER, (sizeof(glslLight) + sizeof(glm::vec4)) * MAX_LIGHTS, 0, GL_DYNAMIC_DRAW);
		glBindBuffer(GL_UNIFORM_BUFFER, 0);
	}
	lightsUsers++;

	std::vector<GLuint> v(paramIDs, paramIDs + OBDEnums::OpenGLIDs::PARAMS);
	programs[programID] = v;
    return v;
}

void TCache::releaseProgram(GLuint programID) {
	programs.erase(programID);
	lightsUsers--;
	if (lightsUsers == 0) {
		glDeleteBuffers(1, &lightsID);
		lightsID = 0;
		if (instancesID != 0) glDeleteBuffers(1, &instancesID);
		instancesID = 0;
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

void TCache::addLight(const glslLight &l, const glm::vec4 &spot) {
	lights->push_back(l);
	spots.push_back(spot);
	lightsPending = true;
}

void TCache::sendLightAmount() {
	GLint id = (GLint) getID(OBDEnums::OpenGLIDs::LIGHT_AMOUNT);
	if (id != -1) glUniform1i(id, std::min((i32) lights->size(), (i32) MAX_LIGHTS));
}

void TCache::uploadLights() {
	if (!lightsPending) return;
	lightsPending = false;

	// The buffer has room for MAX_LIGHTS: the rest are ignored
	i32 lightNumber = std::min((i32) lights->size(), (i32) MAX_LIGHTS);
	sendLightAmount();
	if (lightNumber == 0) return;

	glBindBuffer(GL_UNIFORM_BUFFER, lightsID);
	glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(glslLight) * lightNumber, lights->data());
	for (i32 i = 0; i < lightNumber; i++) {
		if (lights->at(i).type != OBDEnums::LightTypes::LIGHT_SPOT) continue;
		glBufferSubData(GL_UNIFORM_BUFFER, sizeof(glslLight) * MAX_LIGHTS, sizeof(glm::vec4) * lightNumber, spots.data());
		break;
	}
	glBindBufferBase(GL_UNIFORM_BUFFER, 1, lightsID);
}

void TCache::setFrustumCulling(bool f) {
	frustumCulling = f;
}

bool TCache::getFrustumCulling() {
	return frustumCulling;
}

void TCache::enterShader(GLuint programID) {
	outerIDs.push_back(parameterIDs);
	if (programID == 0) return;

	// Each program has its own locations. The ones of a program not created with OBDShaderProgram are
	// unknown, so it has to share them with the current one
	std::map<GLuint, std::vector<GLuint>>::iterator it = programs.find(programID);
	bool known = it != programs.end();
	if (known) parameterIDs = it->second;
	setID(OBDEnums::OpenGLIDs::CURRENT_PROGRAM_ID, programID);
	glUseProgram(programID);
	// The buffer of lights is shared, but each program has its own amount
	if (known) sendLightAmount();
}

void TCache::leaveShader() {
	GLuint inner = getID(OBDEnums::OpenGLIDs::CURRENT_PROGRAM_ID);
	parameterIDs = outerIDs.back();
	outerIDs.pop_back();
	GLuint outer = getID(OBDEnums::OpenGLIDs::CURRENT_PROGRAM_ID);
	if (outer != inner) {
		glUseProgram(outer);
		// There may be new lights since it was left
		sendLightAmount();
	}
}

void TCache::setMinInstances(i32 n) {
	minInstances = n;
}

void TCache::setMeshSorting(bool s) {
	meshSorting = s;
}

bool TCache::getMeshSorting() {
	return meshSorting;
}

void TCache::beginFrame() {
	drawingFrame = true;
	// Even if there are no lights: the program still has the amount of the previous frame
	lightsPending = true;
}

void TCache::endFrame() {
	flushMeshes();
	drawingFrame = false;
	lights->clear();
	spots.clear();
}

bool TCache::canQueue() {
	return meshSorting && drawingFrame && outerIDs.empty();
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

	// Look for copies: consecutive meshes with the same geometry and material
	meshGroups.clear();
	instances.clear();
	const bool instancing = (GLint) getID(OBDEnums::OpenGLIDs::INSTANCE_MODEL) != -1;
	for (size_t i = 0, n; i < meshQueue.size(); i += n) {
		n = 1;
		if (!instancing) continue;
		while (i + n < meshQueue.size() && meshQueue[i].mesh->isCopy(*meshQueue[i + n].mesh)) n++;
		if ((i32) n < minInstances) continue;
		MeshGroup g = {i, n, instances.size()};
		meshGroups.push_back(g);
		for (size_t k = i; k < i + n; k++) instances.push_back(meshQueue[k].mesh->getModelMatrix());
	}

	// The matrices of every group are sent at once
	if (!instances.empty()) {
		if (instancesID == 0) glGenBuffers(1, &instancesID);
		glBindBuffer(GL_ARRAY_BUFFER, instancesID);
		glBufferData(GL_ARRAY_BUFFER, instances.size() * sizeof(glm::mat4), instances.data(), GL_STREAM_DRAW);
	}

	const TMesh *previous = nullptr;
	std::vector<MeshGroup>::iterator group = meshGroups.begin();
	for (size_t i = 0; i < meshQueue.size();) {
		TMesh *m = meshQueue[i].mesh;
		if (group != meshGroups.end() && group->first == i) {
			m->drawInstances(previous, group->count, group->instance);
			i += group->count;
			++group;
		} else {
			m->draw(previous);
			i++;
		}
		previous = m;
	}
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
	meshQueue.clear();
}

bool TCache::canCull() {
	return frustumCulling && outerIDs.empty();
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