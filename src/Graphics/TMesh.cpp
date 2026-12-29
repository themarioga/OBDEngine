#include "TMesh.h"
#include "Frustum.h"

#include <cstring>

TMesh::TMesh(glslMesh *r, OBDMaterial *m) : TEntity() {
	mesh = r;
	material = m;
	cullable = true;

	modelMatrix = glm::mat4(1.0f);

	uploadedMaterial = *material->getGLSLMaterial();
	uploadedTextures = *material->getGLSLActiveTextures();

	// Material
	glGenBuffers(1, &materialID);
	glBindBuffer(GL_UNIFORM_BUFFER, materialID);
	glBufferData(GL_UNIFORM_BUFFER, sizeof(glslMaterial), &uploadedMaterial, GL_DYNAMIC_DRAW);
	glBindBufferBase(GL_UNIFORM_BUFFER, 2, materialID);

	// Textures
	glGenBuffers(1, &textureID);
	glBindBuffer(GL_UNIFORM_BUFFER, textureID);
	glBufferData(GL_UNIFORM_BUFFER, sizeof(glslTexture), &uploadedTextures, GL_DYNAMIC_DRAW);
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

	// Fetch matrices
	glm::mat4 pM = *cache.getProjectionMatrix();
	glm::mat4 vM = *cache.getViewMatrix();
	modelMatrix = cache.getMatrixStack().top();

	// Multiply matrices 
	glm::mat4 MV = vM * modelMatrix;
	glm::mat4 MVP = pM * vM * modelMatrix;

	// Nothing to draw if the mesh is out of the view
	if (cullable && mesh->hasBounds && cache.canCull() && isOutsideFrustum(MVP, mesh->aabbMin, mesh->aabbMax)) return;

	// M, V and P are optional: only send the ones the program uses
	GLint mID = (GLint) cache.getID(OBDEnums::OpenGLIDs::MATRIX_MODEL);
	GLint vID = (GLint) cache.getID(OBDEnums::OpenGLIDs::MATRIX_VIEW);
	GLint pID = (GLint) cache.getID(OBDEnums::OpenGLIDs::MATRIX_PROJECTION);
	if (mID != -1) glUniformMatrix4fv(mID, 1, GL_FALSE, &modelMatrix[0][0]);
	if (vID != -1) glUniformMatrix4fv(vID, 1, GL_FALSE, &vM[0][0]);
	if (pID != -1) glUniformMatrix4fv(pID, 1, GL_FALSE, &pM[0][0]);
	glUniformMatrix4fv(cache.getID(OBDEnums::OpenGLIDs::MATRIX_MV), 1, GL_FALSE, &MV[0][0]);
	glUniformMatrix4fv(cache.getID(OBDEnums::OpenGLIDs::MATRIX_MVP), 1, GL_FALSE, &MVP[0][0]);

	// Camera
	glUniform3fv(cache.getID(OBDEnums::OpenGLIDs::CAMERA_POSITION), 1, &cache.getCameraPosition()[0]);

	// Send material and textures, only if they changed since the last upload
	uploadMaterial();
	glBindBufferBase(GL_UNIFORM_BUFFER, 2, materialID);
	glBindBufferBase(GL_UNIFORM_BUFFER, 3, textureID);

	i32 loadedTextures = 0;
	/*
	* Send active textures if there are any.
	* Those that do exist, identify them.
	*/
	if (material->getGLSLActiveTextures()->diffuseTexture == 1) {
		glActiveTexture(GL_TEXTURE0 + loadedTextures);
		glBindTexture(GL_TEXTURE_2D, material->getTexture(OBDEnums::TextureTypes::TEXTURE_DIFFUSE)->getTexture()->getTextureID());
		glUniform1i(cache.getID(OBDEnums::OpenGLIDs::SAMPLER_DIFFUSE), loadedTextures);
		loadedTextures++;
	}

	if (material->getGLSLActiveTextures()->oclusionsTexture == 1) {
		glActiveTexture(GL_TEXTURE0 + loadedTextures);
		glBindTexture(GL_TEXTURE_2D, material->getTexture(OBDEnums::TextureTypes::TEXTURE_OCLUSIONS)->getTexture()->getTextureID());
		glUniform1i(cache.getID(OBDEnums::OpenGLIDs::SAMPLER_OCLUSIONS), loadedTextures);
		loadedTextures++;
	}

	if (material->getGLSLActiveTextures()->specularTexture == 1) {
		glActiveTexture(GL_TEXTURE0 + loadedTextures);
		glBindTexture(GL_TEXTURE_2D, material->getTexture(OBDEnums::TextureTypes::TEXTURE_SPECULAR)->getTexture()->getTextureID());
		glUniform1i(cache.getID(OBDEnums::OpenGLIDs::SAMPLER_SPECULAR), loadedTextures);
		loadedTextures++;
	}

	if (material->getGLSLActiveTextures()->alphaTexture == 1) {
		glActiveTexture(GL_TEXTURE0 + loadedTextures);
		glBindTexture(GL_TEXTURE_2D, material->getTexture(OBDEnums::TextureTypes::TEXTURE_ALPHA)->getTexture()->getTextureID());
		glUniform1i(cache.getID(OBDEnums::OpenGLIDs::SAMPLER_ALPHA), loadedTextures);
		loadedTextures++;
	}

	// Draw the triangles.
	glBindVertexArray(mesh->VAO);
	glDrawElements(GL_TRIANGLES, mesh->num_indices, GL_UNSIGNED_INT, 0);
	glBindVertexArray(0);
}

void TMesh::endDraw() {
	// Textures stay bound: every entity binds the ones it samples before drawing
}

void TMesh::uploadMaterial() {
	// Compared by value: the material can be edited or replaced at any time
	const glslMaterial *m = material->getGLSLMaterial();
	if (std::memcmp(&uploadedMaterial, m, sizeof(glslMaterial)) != 0) {
		uploadedMaterial = *m;
		glBindBuffer(GL_UNIFORM_BUFFER, materialID);
		glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(glslMaterial), &uploadedMaterial);
	}

	const glslTexture *t = material->getGLSLActiveTextures();
	if (std::memcmp(&uploadedTextures, t, sizeof(glslTexture)) != 0) {
		uploadedTextures = *t;
		glBindBuffer(GL_UNIFORM_BUFFER, textureID);
		glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(glslTexture), &uploadedTextures);
	}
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