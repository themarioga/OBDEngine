#include "OBDSelectable.h"

OBDSelectable::OBDSelectable(OBDSceneNode *parent, u32 id) : OBDEntity(parent) {
	ID = id;
}

OBDSelectable::~OBDSelectable() {
}

u32 OBDSelectable::getID() {
	return ID;
}

void OBDSelectable::setID(u32 id) {
	ID = id;
}

bool OBDSelectable::isSelectable() {
	return ID != 0;
}

bool OBDSelectable::isTouched(const OBDLine &line, f32 &distance) {
	const aabb::AABB box = getBoundingBox();
	f32 enter = 0, leave = 1;
	for (i32 i = 0; i < 3; i++) {
		const f32 start = line.start[i], direction = line.end[i] - start;
		if (direction == 0) {
			if (start < box.lowerBound[i] || start > box.upperBound[i]) return false;
			continue;
		}
		const f32 a = (box.lowerBound[i] - start) / direction, b = (box.upperBound[i] - start) / direction;
		enter = std::max(enter, std::min(a, b));
		leave = std::min(leave, std::max(a, b));
	}
	distance = enter;
	return enter <= leave;
}
