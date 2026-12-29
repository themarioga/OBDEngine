// Minimal stand-in for aabbtree, which is not in the repository: a flat list of boxes.
// It aborts on the misuses that make the real one throw.
#pragma once

#include <cstdlib>
#include <map>
#include <vector>

#include <glm/glm.hpp>

namespace aabb {

struct AABB {
	glm::vec3 lowerBound, upperBound;

	AABB() {}
	AABB(glm::vec3 l, glm::vec3 u) : lowerBound(l), upperBound(u) {}

	void merge(const AABB &a, const AABB &b) {
		lowerBound = glm::min(a.lowerBound, b.lowerBound);
		upperBound = glm::max(a.upperBound, b.upperBound);
	}
};

struct Ray {
	glm::vec3 rayStart, rayEnd, rayDirection, rayInverseDirection;
	glm::ivec3 raySign;
};

struct Tree {
	std::map<unsigned, AABB> boxes;

	void insertParticle(unsigned id, glm::vec3 l, glm::vec3 u) {
		boxes[id] = AABB(l, u);
	}
	void updateParticle(unsigned id, glm::vec3 l, glm::vec3 u) {
		if (!boxes.count(id)) abort();
		boxes[id] = AABB(l, u);
	}
	void removeParticle(unsigned id) {
		if (!boxes.erase(id)) abort();
	}
	// Every box: enough to know which ones are registered
	std::vector<unsigned> query(Ray) {
		std::vector<unsigned> ids;
		for (auto &b : boxes) ids.push_back(b.first);
		return ids;
	}
};

}
