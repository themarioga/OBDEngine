#include "OBDTerrain.h"

// How far from a point getY looks if there is nothing exactly there
#define EPSILON 0.0005f

OBDTerrain::OBDTerrain(OBDSceneNode* parent, std::string path, f32 y_offset, f32 y_scale, i32 step) : OBDSelectable(parent, 0) {
	//Generate terrainmesh
	terrain = new TerTerrain();
	try {
		terrain->setHeightsFromTexture(path.c_str(), y_offset, y_scale, step);
	} catch (std::invalid_argument&) {
		const std::string size = std::to_string(terrain->image_width) + "x" + std::to_string(terrain->image_depth);
		delete terrain;
		throw OBDError("el mapa de alturas '" + path + "', de " + size + ", no se puede usar con step " + std::to_string(step) + ": debe ser 1 o mas y dejar 3 vertices por lado");
	} catch (std::exception&) {
		delete terrain;
		throw OBDError("no se pudo leer el mapa de alturas '" + path + "'");
	}
	terrain->buildMesh();

	// Only until they are in the GPU: the queries use the ones of terrain
	std::vector<f32> *vbo = new std::vector<f32>(terrain->vertices, terrain->vertices+(terrain->num_vertices*8));
	std::vector<u32> *ibo = new std::vector<u32>(terrain->indices, terrain->indices+terrain->num_indices);

	//Octree
	vertex_vector = std::vector<glm::vec3>(terrain->glm_vertices, terrain->glm_vertices + terrain->num_vertices);

	octree = new SDF(vertex_vector, terrain->triangled_indices, terrain->triangle_centroids);
	octree->init();
	octree->build();

	//glslMesh
	mesh = new glslMesh();

	mesh -> num_indices = ibo -> size();

	if (!vertex_vector.empty()) {
		mesh -> hasBounds = true;
		mesh -> aabbMin = mesh -> aabbMax = vertex_vector[0];
		for (std::vector<glm::vec3>::iterator it = vertex_vector.begin(); it != vertex_vector.end(); ++it) {
			mesh -> aabbMin = glm::min(mesh -> aabbMin, *it);
			mesh -> aabbMax = glm::max(mesh -> aabbMax, *it);
		}
	}

	glGenVertexArrays(1, &mesh->VAO);
	glGenBuffers(1, &vboid);
	glGenBuffers(1, &iboid);

	glBindVertexArray(mesh->VAO);

	// load data into vertex buffers
	glBindBuffer(GL_ARRAY_BUFFER, vboid);
	glBufferData(GL_ARRAY_BUFFER, vbo->size() * sizeof(f32), vbo -> data(), GL_STATIC_DRAW);  

	// load data into index buffers
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, iboid);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, ibo -> size() * sizeof(u32), ibo -> data(), GL_STATIC_DRAW);

	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, (3 + 3 + 2) * sizeof(f32), BUFFER_OFFSET(0));
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, (3 + 3 + 2) * sizeof(f32), BUFFER_OFFSET(3 * sizeof(f32)));
	glEnableVertexAttribArray(2);
	glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, (3 + 3 + 2) * sizeof(f32), BUFFER_OFFSET((3 + 3) * sizeof(f32)));
	
	glBindVertexArray(0);
	delete vbo;
	delete ibo;

	//Empty material
	material = new OBDMaterial();

	//Create Node
	terrainNode = new TNode(new TMesh(mesh, material), scaleNode);
}

OBDTerrain::~OBDTerrain() {
	delete terrainNode;
	terrainNode = nullptr;

	glDeleteBuffers(1, &vboid);
	glDeleteBuffers(1, &iboid);
	glDeleteVertexArrays(1, &mesh->VAO);

	delete terrain;
	delete octree;
	delete mesh;
	delete material;

	terrain = nullptr;
	octree = nullptr;
	mesh = nullptr;
	material = nullptr;
}

void OBDTerrain::setTexture(OBDTexture* t) {
    TMesh* m = (TMesh*) terrainNode -> getEntity();
    m -> getMaterial() -> setTexture(t);
}

TMesh *OBDTerrain::getTerrainMesh() {
	TMesh* t = (TMesh*) terrainNode -> getEntity();
	return t;
}

// The octree returns every point of the line in the terrain, without any order
static glm::vec3 closest(const std::vector<glm::vec3> &points, glm::vec3 start) {
	glm::vec3 best = points[0];
	for (size_t i = 1; i < points.size(); i++) {
		if (glm::distance(points[i], start) < glm::distance(best, start)) best = points[i];
	}
	return best;
}

void OBDTerrain::getWorldBox(glm::vec3 &min, glm::vec3 &max) {
	const glm::mat4 world = getWorldMatrix();
	for (int i = 0; i < 8; i++) {
		const glm::vec4 corner(i & 1 ? mesh->aabbMax.x : mesh->aabbMin.x, i & 2 ? mesh->aabbMax.y : mesh->aabbMin.y, i & 4 ? mesh->aabbMax.z : mesh->aabbMin.z, 1);
		const glm::vec3 p(world * corner);
		min = i == 0 ? p : glm::min(min, p);
		max = i == 0 ? p : glm::max(max, p);
	}
}

aabb::AABB OBDTerrain::getBoundingBox() {
	glm::vec3 min, max;
	getWorldBox(min, max);
	return aabb::AABB(min, max);
}

bool OBDTerrain::isSelectable() {
	return OBDSelectable::isSelectable() && mesh->hasBounds;
}

bool OBDTerrain::isTouched(const OBDLine &line, f32 &distance) {
	// The box is faster
	glm::vec3 point;
	if (!OBDSelectable::isTouched(line, distance) || !getRayCollision(line, point)) return false;
	distance = std::min(glm::distance(line.start, point) / glm::distance(line.start, line.end), 1.0f);
	return true;
}

f32 OBDTerrain::getY(f32 x, f32 z) {
	f32 y = 0;
	getY(x, z, y);
	return y;
}

bool OBDTerrain::getY(f32 x, f32 z, f32 &y) {
	if (!mesh->hasBounds) return false;

	// From just below the terrain: the further it starts, the less precise it is
	glm::vec3 min, max;
	getWorldBox(min, max);

	OBDLine line;
	line.start = glm::vec3(x, min.y - 1, z);
	line.end = line.start + glm::vec3(0, 1, 0);

	glm::vec3 point;
	bool found = findCollision(line, true, point);
	if (!found) {
		// If the terrain is rotated or scaled, the rounding may leave out a point of its border: a bit towards the center
		const glm::vec3 center = getWorldMatrix() * glm::vec4(0.5f * (mesh->aabbMin + mesh->aabbMax), 1);
		const glm::vec3 inwards(center.x - x, 0, center.z - z);
		if (glm::length(inwards) <= EPSILON) return false;
		line.start += glm::normalize(inwards) * EPSILON;
		line.end = line.start + glm::vec3(0, 1, 0);
		found = findCollision(line, true, point);
	}
	if (found) y = point.y;
	return found;
}

glm::vec3 OBDTerrain::getRayCollision(OBDLine line) {
	glm::vec3 point(0);
	getRayCollision(line, point);
	return point;
}

bool OBDTerrain::getRayCollision(OBDLine line, glm::vec3 &point) {
	return findCollision(line, false, point);
}

bool OBDTerrain::findCollision(OBDLine line, bool endless, glm::vec3 &point) {
	// It, or any node above it, may have moved
	const glm::mat4 world = getWorldMatrix(), inverse = glm::inverse(world);
	line.start = inverse * glm::vec4(line.start, 1);
	line.end = inverse * glm::vec4(line.end, 1);

	const f32 length = glm::length(line.end - line.start);
	if (!(length > 0)) return false;
	glm::vec3 direction = (line.end - line.start) / length;

	// Both ends are part of the line, but the rounding may leave them out
	const f32 margin = endless ? 0 : 1e-4f + 1e-5f * length;
	glm::vec3 source = line.start - margin * direction;
	std::vector<glm::vec3> res = octree->query(source, direction);
	if (!endless) {
		res.erase(std::remove_if(res.begin(), res.end(), [&](const glm::vec3 &p) {
			return glm::dot(p - line.start, direction) > length + margin;
		}), res.end());
	}
	if (res.empty()) return false;

	point = glm::vec3(world * glm::vec4(closest(res, line.start), 1));
	return true;
}
