#include "TImage.h"

TImage::TImage(GLuint pID, ResourceIMG *d){	
	resourceUse = d->use();
	programID = pID;
	data = d;
	m = glm::mat4(1.0f);
	placed = false;
	inPixels = false;

	// Create a quad in which to render the image.
	float quad[20] = {
		-1.0f,  1.0f, 0.0f, 0.0f, 0.0f,
		-1.0f, -1.0f, 0.0f, 0.0f, 1.0f,
		 1.0f, -1.0f, 0.0f, 1.0f, 1.0f,
		 1.0f,  1.0f, 0.0f, 1.0f, 0.0f
	};
	
	// Vertex ids
	unsigned short elem[6] = {
		0, 1, 2,
		0, 2, 3
	};

	glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &vert_buf);
    glGenBuffers(1, &elem_buf);

	glBindVertexArray(VAO);

	// load data into vertex buffers
    glBindBuffer(GL_ARRAY_BUFFER, vert_buf);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);

	// load data into index buffers
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, elem_buf);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(elem), elem, GL_STATIC_DRAW);

	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, (3 + 2) * sizeof(f32), BUFFER_OFFSET(0));
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, (3 + 2) * sizeof(f32), BUFFER_OFFSET(3 * sizeof(f32)));
	
	glBindVertexArray(0);

	mvpID = glGetUniformLocation(programID, "MVP");
	textureID = glGetUniformLocation(programID, "imageTexture");

	vp = glm::ortho(-1.0f, 1.0f, -1.0f, 1.0f, -1.0f, 1.0f);
}

TImage::~TImage(){
	glDeleteBuffers(1, &vert_buf);
	glDeleteBuffers(1, &elem_buf);
	glDeleteVertexArrays(1, &VAO);
}

void TImage::beginDraw(){
	cache.flushAll();
	TCache::OwnProgram own(cache, programID);
	// The window may have changed since it was placed
	if (placed && screenSize != cache.getScreenSize()) refreshMatrix();
	glm::mat4 mvp = vp * m;
	glUniformMatrix4fv(mvpID, 1, GL_FALSE, glm::value_ptr(mvp));

	//Texture
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, data->getTextureID());
	glUniform1i(textureID, 0);

	// Draw the triangles!
	glBindVertexArray(VAO);
	glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, 0);
	glBindVertexArray(0);
}

void TImage::endDraw(){
	// Free buffers
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, 0);
}

void TImage::setPosition(glm::vec3 p){
	position = glm::vec4(p, 1);
	placed = true;
	inPixels = false;
	refreshMatrix();
}

void TImage::setScreenPosition(glm::vec2 p, f32 z){
	pixels = p;
	position = glm::vec4(0, 0, z, 1);
	placed = true;
	inPixels = true;
	refreshMatrix();
}

void TImage::refreshMatrix(){
	screenSize = cache.getScreenSize();
	if (inPixels) {
		position.x = (2 * pixels.x - screenSize.x) / data->getWidth();
		position.y = (2 * pixels.y - screenSize.y) / data->getHeight();
	}
	const glm::vec3 ratio(data->getWidth() / screenSize.x, data->getHeight() / screenSize.y, 1);
	m = glm::translate(glm::scale(glm::mat4(1.0f), ratio), glm::vec3(position.x, -position.y, position.z));
}

glm::vec3 TImage::getPosition(){
	return glm::vec4(position);
}