#include "TMesh.h"
#include "Frustum.h"

#include <cmath>
#include <cstring>

TMesh::TMesh(glslMesh *r, OBDMaterial *m) : TEntity() {
	mesh = r;
	material = m;
	cullable = true;

	modelMatrix = glm::mat4(1.0f);

	values = *material->getGLSLMaterial();
	textures = *material->getGLSLActiveTextures();
	std::memset(textureIDs, 0, sizeof(textureIDs)); // Filled by the first refreshMaterial
	materialPending = false;
	texturesPending = false;
	refreshSortKey();

	// Material
	glGenBuffers(1, &materialID);
	glBindBuffer(GL_UNIFORM_BUFFER, materialID);
	glBufferData(GL_UNIFORM_BUFFER, sizeof(glslMaterial), &values, GL_DYNAMIC_DRAW);
	glBindBufferBase(GL_UNIFORM_BUFFER, 2, materialID);

	// Textures
	glGenBuffers(1, &textureID);
	glBindBuffer(GL_UNIFORM_BUFFER, textureID);
	glBufferData(GL_UNIFORM_BUFFER, sizeof(glslTexture), &textures, GL_DYNAMIC_DRAW);
	glBindBufferBase(GL_UNIFORM_BUFFER, 3, textureID);
}

TMesh::~TMesh() {
	// The VAO is not ours: it belongs to whoever created the glslMesh
	glDeleteBuffers(1, &materialID);
	glDeleteBuffers(1, &textureID);
}

void TMesh::beginDraw() { 
	// Lights visited since the last upload
	cache.uploadLights();

	// Multiply matrices 
	modelMatrix = cache.getMatrixStack().top();
	MV = *cache.getViewMatrix() * modelMatrix;
	MVP = cache.getViewProjectionMatrix() * modelMatrix;

	// Nothing to draw if the mesh is out of the view
	if (cullable && mesh->hasBounds && cache.canCull() && isOutsideFrustum(MVP, mesh->aabbMin, mesh->aabbMax)) return;

	refreshMaterial();

	// Draw it later, next to the ones with the same material
	if (cache.canQueue()) cache.queueMesh(this);
	else draw(nullptr);
}

void TMesh::endDraw() {
	// Textures stay bound: every entity binds the ones it samples before drawing
}

void TMesh::draw(const TMesh *previous) {
	bindState(previous);

	// Each program uses the uniforms or the attribute
	GLint mID = (GLint) cache.getID(OBDEnums::OpenGLIDs::MATRIX_MODEL);
	GLint mvID = (GLint) cache.getID(OBDEnums::OpenGLIDs::MATRIX_MV);
	GLint mvpID = (GLint) cache.getID(OBDEnums::OpenGLIDs::MATRIX_MVP);
	GLint instanceID = (GLint) cache.getID(OBDEnums::OpenGLIDs::INSTANCE_MODEL);
	if (mID != -1) glUniformMatrix4fv(mID, 1, GL_FALSE, &modelMatrix[0][0]);
	if (mvID != -1) glUniformMatrix4fv(mvID, 1, GL_FALSE, &MV[0][0]);
	if (mvpID != -1) glUniformMatrix4fv(mvpID, 1, GL_FALSE, &MVP[0][0]);
	if (instanceID != -1) {
		// The same value for every vertex, without a buffer. A matrix takes one attribute per column
		for (i32 i = 0; i < 4; i++) glVertexAttrib4fv(instanceID + i, &modelMatrix[i][0]);
	}

	// Draw the triangles.
	glDrawElements(GL_TRIANGLES, mesh->num_indices, GL_UNSIGNED_INT, 0);
}

void TMesh::drawInstances(const TMesh *previous, size_t count, size_t first) {
	bindState(previous);

	const GLint instanceID = (GLint) cache.getID(OBDEnums::OpenGLIDs::INSTANCE_MODEL);
	for (i32 i = 0; i < 4; i++) {
		glEnableVertexAttribArray(instanceID + i);
		glVertexAttribPointer(instanceID + i, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), BUFFER_OFFSET(first * sizeof(glm::mat4) + i * sizeof(glm::vec4)));
		glVertexAttribDivisor(instanceID + i, 1);
	}

	glDrawElementsInstanced(GL_TRIANGLES, mesh->num_indices, GL_UNSIGNED_INT, 0, count);

	// The VAO is shared with the meshes that are drawn one by one
	for (i32 i = 0; i < 4; i++) glDisableVertexAttribArray(instanceID + i);
}

void TMesh::bindState(const TMesh *previous) {
	if (previous == nullptr) sendCamera();
	if (previous == nullptr || !sameMaterial(*previous)) bindMaterial();
	if (previous == nullptr || previous->mesh->VAO != mesh->VAO) glBindVertexArray(mesh->VAO);
}

void TMesh::sendCamera() {
	// V and P are optional: only send the ones the program uses
	GLint vID = (GLint) cache.getID(OBDEnums::OpenGLIDs::MATRIX_VIEW);
	GLint pID = (GLint) cache.getID(OBDEnums::OpenGLIDs::MATRIX_PROJECTION);
	if (vID != -1) glUniformMatrix4fv(vID, 1, GL_FALSE, glm::value_ptr(*cache.getViewMatrix()));
	if (pID != -1) glUniformMatrix4fv(pID, 1, GL_FALSE, glm::value_ptr(*cache.getProjectionMatrix()));
	glUniform3fv(cache.getID(OBDEnums::OpenGLIDs::CAMERA_POSITION), 1, &cache.getCameraPosition()[0]);
}

void TMesh::bindMaterial() {
	// Update the buffers only if the material changed since the last upload
	if (materialPending) {
		glBindBuffer(GL_UNIFORM_BUFFER, materialID);
		glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(glslMaterial), &values);
		materialPending = false;
	}
	if (texturesPending) {
		glBindBuffer(GL_UNIFORM_BUFFER, textureID);
		glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(glslTexture), &textures);
		texturesPending = false;
	}
	glBindBufferBase(GL_UNIFORM_BUFFER, 2, materialID);
	glBindBufferBase(GL_UNIFORM_BUFFER, 3, textureID);

	/*
	* Send active textures if there are any.
	* Those that do exist, identify them.
	*/
	i32 loadedTextures = 0;
	if (textures.diffuseTexture == 1) {
		glActiveTexture(GL_TEXTURE0 + loadedTextures);
		glBindTexture(GL_TEXTURE_2D, textureIDs[DIFFUSE]);
		glUniform1i(cache.getID(OBDEnums::OpenGLIDs::SAMPLER_DIFFUSE), loadedTextures);
		loadedTextures++;
	}

	if (textures.oclusionsTexture == 1) {
		glActiveTexture(GL_TEXTURE0 + loadedTextures);
		glBindTexture(GL_TEXTURE_2D, textureIDs[OCLUSIONS]);
		glUniform1i(cache.getID(OBDEnums::OpenGLIDs::SAMPLER_OCLUSIONS), loadedTextures);
		loadedTextures++;
	}

	if (textures.specularTexture == 1) {
		glActiveTexture(GL_TEXTURE0 + loadedTextures);
		glBindTexture(GL_TEXTURE_2D, textureIDs[SPECULAR]);
		glUniform1i(cache.getID(OBDEnums::OpenGLIDs::SAMPLER_SPECULAR), loadedTextures);
		loadedTextures++;
	}

	if (textures.alphaTexture == 1) {
		glActiveTexture(GL_TEXTURE0 + loadedTextures);
		glBindTexture(GL_TEXTURE_2D, textureIDs[ALPHA]);
		glUniform1i(cache.getID(OBDEnums::OpenGLIDs::SAMPLER_ALPHA), loadedTextures);
		loadedTextures++;
	}
}

void TMesh::refreshMaterial() {
	// Compared by value: the material can be edited or replaced at any time
	const glslMaterial *m = material->getGLSLMaterial();
	const glslTexture *t = material->getGLSLActiveTextures();
	const GLuint ids[TEXTURES] = {
		t->diffuseTexture == 1 ? material->getTexture(OBDEnums::TextureTypes::TEXTURE_DIFFUSE)->getTexture()->getTextureID() : 0,
		t->oclusionsTexture == 1 ? material->getTexture(OBDEnums::TextureTypes::TEXTURE_OCLUSIONS)->getTexture()->getTextureID() : 0,
		t->specularTexture == 1 ? material->getTexture(OBDEnums::TextureTypes::TEXTURE_SPECULAR)->getTexture()->getTextureID() : 0,
		t->alphaTexture == 1 ? material->getTexture(OBDEnums::TextureTypes::TEXTURE_ALPHA)->getTexture()->getTextureID() : 0
	};

	bool changed = false;
	if (std::memcmp(&values, m, sizeof(values)) != 0) {
		values = *m;
		materialPending = changed = true;
	}
	if (std::memcmp(&textures, t, sizeof(textures)) != 0) {
		textures = *t;
		texturesPending = changed = true;
	}
	if (std::memcmp(textureIDs, ids, sizeof(ids)) != 0) {
		std::memcpy(textureIDs, ids, sizeof(ids));
		changed = true;
	}
	if (changed) refreshSortKey();
}

static uint64_t hash(const void *data, size_t size) {
	uint64_t h = 14695981039346656037ull;
	for (size_t i = 0; i < size; i++) h = (h ^ ((const unsigned char*) data)[i]) * 1099511628211ull;
	return h ^ (h >> 32);
}

void TMesh::refreshSortKey() {
	// Transparent meshes go last and are only sorted by their depth, so all of them have the same key
	if (textures.alphaTexture == 1) {
		sortKey = 1ull << 63;
		return;
	}
	// 15 bits for the textures, 24 for the material and 24 for the geometry. Two different materials
	// can have the same key, but they are compared by value before drawing
	sortKey = (hash(textureIDs, sizeof(textureIDs)) & 0x7FFF) << 48
		| (hash(&values, sizeof(values)) & 0xFFFFFF) << 24
		| (uint64_t) (mesh->VAO & 0xFFFFFF);
}

bool TMesh::sameMaterial(const TMesh &m) const {
	return std::memcmp(&values, &m.values, sizeof(values)) == 0
		&& std::memcmp(&textures, &m.textures, sizeof(textures)) == 0
		&& std::memcmp(textureIDs, m.textureIDs, sizeof(textureIDs)) == 0;
}

bool TMesh::isCopy(const TMesh &m) const {
	return mesh->VAO == m.mesh->VAO && mesh->num_indices == m.mesh->num_indices && sameMaterial(m);
}

const glm::mat4 &TMesh::getModelMatrix() const {
	return modelMatrix;
}

uint64_t TMesh::getSortKey() const {
	return sortKey;
}

f32 TMesh::getDepth() const {
	if (textures.alphaTexture != 1) return 0;
	const glm::vec3 center = mesh->hasBounds ? 0.5f * (mesh->aabbMin + mesh->aabbMax) : glm::vec3(0);
	const f32 depth = (MV * glm::vec4(center, 1)).z;
	// Without a valid position it has no order, and it cannot break the one of the rest
	return std::isfinite(depth) ? depth : 0;
}

void TMesh::setCullable(bool c) {
	cullable = c;
}

bool TMesh::getCullable() {
	return cullable;
}

void TMesh::setMaterial(OBDMaterial *m) {
	material = m;
}

OBDMaterial *TMesh::getMaterial() {
	return material;
}