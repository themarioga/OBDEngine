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
