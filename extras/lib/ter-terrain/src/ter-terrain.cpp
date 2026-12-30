#include <ter-terrain/ter-terrain.h>
#include <iostream>
#include <stdexcept>
#include <string>

// Implemented in ResourceIMG.cpp
#include <stb_image/stb_image.h>

float ter_util_vec3_module(glm::vec3 p, int Xaxis, int Yaxis, int Zaxis) {
  	return sqrtf(p.x * p.x * Xaxis + p.y * p.y * Yaxis + p.z * p.z * Zaxis);
}

TerTerrain::TerTerrain(){
	this->vertices = nullptr;
	this->glm_vertices = nullptr;
	this->heights = nullptr;
	this->indices = nullptr;
	this->width = this->height = this->depth = 0;
	this->image_width = this->image_depth = 0;
	this->step = 1;
	this->num_vertices = this->num_indices = 0;
}

TerTerrain::~TerTerrain(){
	free(this->vertices);
	free(this->glm_vertices);
	free(this->heights);
	free(this->indices);
}

void TerTerrain::setHeightsFromTexture(const char *path, float y_offset, float y_scale, int step){
	int i_w, i_h, i_c;

	//Get image data
	unsigned char *data = stbi_load(
		path,
		&i_w, &i_h, &i_c,
		1
	);

	if (!data) {
		throw std::runtime_error(std::string("Failed to load heightmap image ") + path);
	}
	
	uint8_t *pixels = (uint8_t *) data;

	//Generate heightmap
	this->image_width = i_w;
	this->image_depth = i_h;

	//The normals need three vertices in each side
	if (step < 1 || (i_w - 1) / step < 2 || (i_h - 1) / step < 2) {
		free(data);
		throw std::invalid_argument("Heightmap too small for this step");
	}

	this->step = step;
	this->width = (i_w - 1) / step + 1;
	this->depth = (i_h - 1) / step + 1;

	this->heights = (float*)malloc(this->width * this->depth * sizeof(float));

	float min_h = 0;
	float max_h = 0;
	for (int x = 0; x < this->width; x++) {
		for (int z = 0; z < this->depth; z++) {
			float h = pixels[(x * step) + (i_w * z * step)];

			/* Normalize height to [-1, 1] */ 
			h = h / 127.5 - 1.0f;

			/* Apply offset */
			h += y_offset;

			/* Apply scale */
			h *= y_scale;

			if (h < min_h) min_h = h;
			if (h > max_h) max_h = h;

			setHeightAt(x, z, h);
		}
	}
	
	this->height = max_h - min_h;

	free(data);
}

void TerTerrain::buildMesh(){
	//If this happens then the terrain is not visible
	if (this->width == 0 || this->depth == 0) {
		this->num_indices = 0;
		return;
	}

	int vertices_w = this->width;
	int vertices_d = this->depth;
	unsigned int num_indices = (this->width - 1) * (this->depth - 1) * 6;

	//Prepare memory
	this->vertices = (float*)malloc(vertices_w * vertices_d * 8 * sizeof(float)); //8 data per vertex
	this->glm_vertices = (glm::vec3*)malloc(vertices_w * vertices_d * sizeof(glm::vec3));
	this->num_vertices = 0;
	this->indices = (unsigned int*)malloc(num_indices * sizeof(unsigned int));

	/* Add each vertex in the grid. We are going to render using an index buffer
	* so we don't need to duplicate vertices, which reduces massively the
	* storage requirements for the vertex data, since terrains have high
	* vertex counts.
	*/
	unsigned int index = 0;
	for (int vx = 0; vx < vertices_w; vx++) {
		for (int vz = 0; vz < vertices_d; vz++) {
			float vy = TERRAIN(this, vx, vz);
			glm::vec3 n0 = calculate_normal(vx, vz);
			/* Where its pixel is */
			float px = vx * this->step;
			float pz = vz * this->step;
			this->vertices[index++] = px;
			this->vertices[index++] = (float) vy;
			this->vertices[index++] = pz;
			this->vertices[index++] = (float) n0.x;
			this->vertices[index++] = (float) n0.y;
			this->vertices[index++] = (float) n0.z;
			this->vertices[index++] = px / this->image_width;
			this->vertices[index++] = pz / this->image_depth;

			this->glm_vertices[this->num_vertices] = glm::vec3(px, vy, pz);

			this->num_vertices++;
		}
	}

	/* Initialize the number of rendering indices so it covers the entire
	* terrain. */

	index = 0;
	/* The vertex (x, z) is the number x * depth + z */
	for(int x = 0; x < (this->width - 1); x++){
		for(int z = 0; z < this->depth; z++){
			/* right */
			if(z != this->depth - 1){
				this->indices[index++] = z + (x * this->depth);
				this->indices[index++] = z + 1 + (x * this->depth);
				this->indices[index++] = z + ((x + 1) * this->depth);
			}
			/* left */
			if(z != 0){
				this->indices[index++] = z + (x * this->depth);
				this->indices[index++] = z + ((x + 1) * this->depth);
				this->indices[index++] = (z - 1) + ((x + 1) * this->depth);
			}
		}
	}

	this->num_indices = index;

	assert(num_indices == this->num_indices);

	// TRIANGLES
	assert(this->num_indices % 3 == 0);

	this->triangled_indices.reserve(this->num_indices/3);
	this->triangle_centroids.reserve(this->num_indices/3);

	index = 0;
	for (int i = 0; i < this->num_indices; i += 3){
		//Triangle
		std::array<unsigned int, 3> temp_index = {{this->indices[i], this->indices[i+1], this->indices[i+2]}};
		this->triangled_indices.push_back(temp_index);

		//Centroid
		glm::vec3 v1 = this->glm_vertices[this->indices[i]];
		glm::vec3 v2 = this->glm_vertices[this->indices[i+1]];
		glm::vec3 v3 = this->glm_vertices[this->indices[i+2]];

		glm::vec3 b((v1.x + v2.x + v3.x) / 3, (v1.y + v2.y + v3.y) / 3, (v1.z + v2.z + v3.z) / 3);

		this->triangle_centroids.push_back(b);
	}
}

glm::vec3 TerTerrain::calculate_normal(unsigned int x, unsigned int z) {
	assert((x >= 0 && x < this->width) && (z >= 0 && z < this->depth));
	if (x <= 0) x = 1;
	if (z <= 0) z = 1;
	if (x >= this->width-1) x = this->width-2;
	if (z >= this->depth-1) z = this->depth-2;
	float hl = TERRAIN(this, x - 1, z);
	float hr = TERRAIN(this, x + 1, z);
	float hd = TERRAIN(this, x, z + 1); /* Terrain expands towards +Z */
	float hu = TERRAIN(this, x, z - 1);
	glm::vec3 n = glm::vec3(hl - hr, 2.0f * this->step, hu - hd);
	float m = ter_util_vec3_module(n, 1, 1, 1);
	if (m > 0) {
		n.x /= m;
		n.y /= m;
		n.z /= m;
	}
	return n;
}

void TerTerrain::setHeightAt(unsigned int x, unsigned int z, float h){
	assert((x >= 0 && x < this->width) && (z >= 0 && z < this->depth));

	TERRAIN(this, x, z) = h;
}

float TerTerrain::getHeightAt(unsigned int x, unsigned int z){
	assert((x >= 0 && x < this->width) && (z >= 0 && z < this->depth));
	
	return TERRAIN(this, x, z);
}