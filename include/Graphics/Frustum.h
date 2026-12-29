#ifndef FRUSTUM_H
#define FRUSTUM_H

#include <glm/glm.hpp>

/**
 * @brief Check if a box is completely outside the view, given the matrix that takes it to clip space.
 * It is conservative: when in doubt, and for some big boxes near the corners, it returns false.
 * 
 * @param mvp projection * view * model
 * @param min lower corner of the box, in the space of the model
 * @param max upper corner of the box, in the space of the model
 */
inline bool isOutsideFrustum(const glm::mat4 &mvp, const glm::vec3 &min, const glm::vec3 &max) {
	const glm::vec3 center = (min + max) * 0.5f;
	const glm::vec3 half = (max - min) * 0.5f;
	const glm::vec4 w(mvp[0][3], mvp[1][3], mvp[2][3], mvp[3][3]);

	// A point is visible if -w <= x, y, z <= w. Each one of those limits is a plane
	for (int axis = 0; axis < 3; axis++) {
		const glm::vec4 row(mvp[0][axis], mvp[1][axis], mvp[2][axis], mvp[3][axis]);
		for (int side = 0; side < 2; side++) {
			const glm::vec4 plane = side ? w - row : w + row;
			// The corner of the box that goes further into the visible side
			const glm::vec3 size = glm::abs(glm::vec3(plane));
			const float furthest = glm::dot(glm::vec3(plane), center) + glm::dot(size, half) + plane.w;
			// Margin for the rounding errors
			const float margin = 1e-5f * (glm::dot(size, glm::abs(center) + half) + glm::abs(plane.w));
			if (furthest < -margin) return true;
		}
	}
	return false;
}

#endif
