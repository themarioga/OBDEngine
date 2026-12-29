// Minimal stand-in for aabbtree, which is not in the repository: a flat list of boxes.
// It aborts on the misuses that make the real one throw.
#pragma once

#include <algorithm>
#include <cmath>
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
	// A ray without direction touches every box
	std::vector<unsigned> query(Ray r) {
		std::vector<unsigned> ids;
		for (auto &b : boxes) {
			float enter = 0, leave = INFINITY;
			for (int i = 0; i < 3; i++) {
				float x = (b.second.lowerBound[i] - r.rayStart[i]) * r.rayInverseDirection[i];
				float y = (b.second.upperBound[i] - r.rayStart[i]) * r.rayInverseDirection[i];
				// Not a number if the ray is parallel to this side, and inside it
				if (std::isnan(x) || std::isnan(y)) continue;
				enter = std::max(enter, std::min(x, y));
				leave = std::min(leave, std::max(x, y));
			}
			if (enter <= leave) ids.push_back(b.first);
		}
		return ids;
	}
};

}
