#include "TCache.h"
#include "TMesh.h"

#include <cmath>
#include <limits>

// LightBuffer: the first lights, their spots, the rest of the lights and their spots
#define SPOTS_OFFSET (sizeof(glslLight) * FIRST_LIGHTS)
#define MORE_LIGHTS_OFFSET (SPOTS_OFFSET + sizeof(glm::vec4) * FIRST_LIGHTS)
#define MORE_SPOTS_OFFSET (MORE_LIGHTS_OFFSET + sizeof(glslLight) * (MAX_LIGHTS - FIRST_LIGHTS))
#define LIGHTS_SIZE (MORE_SPOTS_OFFSET + sizeof(glm::vec4) * (MAX_LIGHTS - FIRST_LIGHTS))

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
	ignoredLights = warnedLights = ignoredCapacity = 0;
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

	// Old copies of the shader, or others, may have room for less lights
	i32 capacity = MAX_LIGHTS;
	if (paramIDs[OBDEnums::OpenGLIDs::BUFFER_LIGHT] != GL_INVALID_INDEX) {
		GLint size = 0;
		glGetActiveUniformBlockiv(programID, paramIDs[OBDEnums::OpenGLIDs::BUFFER_LIGHT], GL_UNIFORM_BLOCK_DATA_SIZE, &size);
		if (size < (GLint) LIGHTS_SIZE) capacity = std::min(size / (i32) sizeof(glslLight), FIRST_LIGHTS);
	}
	lightCapacities[programID] = capacity;

	// Lights, in a single buffer for every program
	if (lightsUsers == 0) {
		glGenBuffers(1, &lightsID);
		glBindBuffer(GL_UNIFORM_BUFFER, lightsID);
		glBufferData(GL_UNIFORM_BUFFER, LIGHTS_SIZE, 0, GL_DYNAMIC_DRAW);
		glBindBuffer(GL_UNIFORM_BUFFER, 0);
	}
	lightsUsers++;

	std::vector<GLuint> v(paramIDs, paramIDs + OBDEnums::OpenGLIDs::PARAMS);
	programs[programID] = v;
    return v;
}

void TCache::releaseProgram(GLuint programID) {
	programs.erase(programID);
	lightCapacities.erase(programID);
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
	if (id == -1) return;
	const i32 amount = lights->size(), capacity = lightCapacity();
	glUniform1i(id, std::min(amount, capacity));
	if (amount - capacity > ignoredLights) {
		ignoredLights = amount - capacity;
		ignoredCapacity = capacity;
	}
}

i32 TCache::lightCapacity() {
	std::map<GLuint, i32>::iterator it = lightCapacities.find(getID(OBDEnums::OpenGLIDs::CURRENT_PROGRAM_ID));
	return it != lightCapacities.end() ? it->second : FIRST_LIGHTS;
}

void TCache::uploadLights() {
	if (!lightsPending) return;
	lightsPending = false;

	// The buffer has room for MAX_LIGHTS: the rest are ignored
	i32 lightNumber = std::min((i32) lights->size(), (i32) MAX_LIGHTS);
	sendLightAmount();
	if (lightNumber == 0) return;

	glBindBuffer(GL_UNIFORM_BUFFER, lightsID);
	const i32 first = std::min(lightNumber, (i32) FIRST_LIGHTS), more = lightNumber - first;
	glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(glslLight) * first, lights->data());
	if (more > 0) glBufferSubData(GL_UNIFORM_BUFFER, MORE_LIGHTS_OFFSET, sizeof(glslLight) * more, lights->data() + first);
	for (i32 i = 0; i < lightNumber; i++) {
		if (lights->at(i).type != OBDEnums::LightTypes::LIGHT_SPOT) continue;
		glBufferSubData(GL_UNIFORM_BUFFER, SPOTS_OFFSET, sizeof(glm::vec4) * first, spots.data());
		if (more > 0) glBufferSubData(GL_UNIFORM_BUFFER, MORE_SPOTS_OFFSET, sizeof(glm::vec4) * more, spots.data() + first);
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

TCache::OwnProgram::OwnProgram(TCache &c, GLuint programID) : cache(c) {
	changed = programID != 0 && programID != cache.getID(OBDEnums::OpenGLIDs::CURRENT_PROGRAM_ID);
	if (changed) cache.enterShader(programID);
}

TCache::OwnProgram::~OwnProgram() {
	if (changed) cache.leaveShader();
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
	flushAll();
	drawingFrame = false;
	transparentPrograms.clear();
	lights->clear();
	spots.clear();

	// Not in every frame
	if (ignoredLights > warnedLights) {
		warnedLights = ignoredLights;
		std::cerr << "Aviso: hay " << ignoredCapacity + ignoredLights << " luces activas, y un programa de shaders solo admite " << ignoredCapacity << ": las últimas no lo iluminan" << std::endl;
	}
	ignoredLights = 0;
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

	meshRun.clear();
	for (size_t i = 0; i < meshQueue.size(); i++) meshRun.push_back(meshQueue[i].mesh);
	meshQueue.clear();
	drawMeshRun();
}

void TCache::flushAll() {
	flushMeshes();
	flushTransparents();
}

bool TCache::canQueueTransparent() {
	return meshSorting && drawingFrame;
}

f32 TCache::getDepth(glm::vec3 position) {
	const f32 depth = (viewMatrix * glm::vec4(position, 1)).z;
	// Without a valid position it has no order, and it cannot break the one of the rest
	return std::isfinite(depth) ? depth : 0;
}

void TCache::queueTransparent(TEntity *e, f32 depth, bool divisible) {
	Transparent t = {depth, e, nullptr, 0, divisible};
	addTransparent(t);
}

void TCache::queueTransparent(TMesh *m) {
	Transparent t = {m->getDepth(), m, m, 0, false};
	addTransparent(t);
}

void TCache::addTransparent(Transparent t) {
	// There are few programs, and it is usually the last one
	size_t i = transparentPrograms.size();
	while (i > 0 && transparentPrograms[i - 1] != parameterIDs) i--;
	if (i == 0) {
		transparentPrograms.push_back(parameterIDs);
		i = transparentPrograms.size();
	}
	t.program = i - 1;
	transparents.push_back(t);
}

void TCache::flushTransparents() {
	if (transparents.empty()) return;

	struct Piece {
		f32 depth, from, to;
		size_t index;
	};
	std::vector<Piece> pieces;
	std::vector<f32> cuts;
	const f32 infinity = std::numeric_limits<f32>::infinity();
	for (size_t i = 0; i < transparents.size(); i++) {
		if (transparents[i].divisible) continue;
		Piece p = {transparents[i].depth, -infinity, infinity, i};
		pieces.push_back(p);
		cuts.push_back(p.depth);
	}
	std::sort(cuts.begin(), cuts.end());

	// Divide the rest where there is something else among their parts
	for (size_t i = 0; i < transparents.size(); i++) {
		if (!transparents[i].divisible) continue;
		f32 from = -infinity;
		while (from < infinity) {
			const f32 depth = transparents[i].entity->nextDepth(from);
			if (depth == infinity) break;
			std::vector<f32>::iterator cut = std::lower_bound(cuts.begin(), cuts.end(), depth);
			Piece p = {depth, from, cut != cuts.end() ? *cut : infinity, i};
			pieces.push_back(p);
			from = p.to;
		}
	}
	std::sort(pieces.begin(), pieces.end(), [](const Piece &a, const Piece &b) {
		return a.depth != b.depth ? a.depth < b.depth : a.index < b.index;
	});

	const std::vector<GLuint> currentIDs = parameterIDs;
	size_t program = transparentPrograms.size();
	meshRun.clear();
	for (size_t i = 0; i < pieces.size(); i++) {
		const Transparent &t = transparents[pieces[i].index];
		if (t.program != program) {
			drawMeshRun();
			program = t.program;
			useLocations(transparentPrograms[program]);
		}
		// The consecutive meshes are drawn together, because there may be copies
		if (t.mesh != nullptr) {
			meshRun.push_back(t.mesh);
			continue;
		}
		drawMeshRun();
		t.entity->drawTransparent(pieces[i].from, pieces[i].to);
	}
	drawMeshRun();
	useLocations(currentIDs);
	transparents.clear();
}

void TCache::useLocations(const std::vector<GLuint> &ids) {
	const GLuint previous = getID(OBDEnums::OpenGLIDs::CURRENT_PROGRAM_ID);
	parameterIDs = ids;
	const GLuint next = getID(OBDEnums::OpenGLIDs::CURRENT_PROGRAM_ID);
	if (next != previous) glUseProgram(next);
}

void TCache::drawMeshRun() {
	if (meshRun.empty()) return;

	// Look for copies: consecutive meshes with the same geometry and material
	meshGroups.clear();
	instances.clear();
	const bool instancing = (GLint) getID(OBDEnums::OpenGLIDs::INSTANCE_MODEL) != -1;
	for (size_t i = 0, n; i < meshRun.size(); i += n) {
		n = 1;
		if (!instancing) continue;
		while (i + n < meshRun.size() && meshRun[i]->isCopy(*meshRun[i + n])) n++;
		if ((i32) n < minInstances) continue;
		MeshGroup g = {i, n, instances.size()};
		meshGroups.push_back(g);
		for (size_t k = i; k < i + n; k++) instances.push_back(meshRun[k]->getModelMatrix());
	}

	// The matrices of every group are sent at once
	if (!instances.empty()) {
		if (instancesID == 0) glGenBuffers(1, &instancesID);
		glBindBuffer(GL_ARRAY_BUFFER, instancesID);
		glBufferData(GL_ARRAY_BUFFER, instances.size() * sizeof(glm::mat4), instances.data(), GL_STREAM_DRAW);
	}

	const TMesh *previous = nullptr;
	std::vector<MeshGroup>::iterator group = meshGroups.begin();
	for (size_t i = 0; i < meshRun.size();) {
		TMesh *m = meshRun[i];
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
	meshRun.clear();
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