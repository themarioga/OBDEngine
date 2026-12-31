#include "OBDAnimation.h"

OBDAnimation::OBDAnimation(OBDSceneNode* p, std::vector<ResourceOBJ*> *o, ResourceMTL *m) : OBDSelectable(p, 0) {
	objects = o;

	frames = new std::vector<OBDMesh*>();
	frames->reserve(o->size());

	numberOfFrames = o->size();
	currentFrame = 0;
	nextFrame = 0;
	framesPerSecond = 24;
	pending = 0;

	auto it = m->getResource()->begin();

	material = new OBDMaterial(m, it->first);

	bool ignored = m->getResource()->size() > 1;
	for (ResourceOBJ *frame : *o) ignored |= frame->getMeshes()->size() > 1;
	if (ignored) {
		std::cerr << "Aviso: una animacion solo usa la primera malla de cada fichero y el primer material: '"
			<< (o->empty() ? m : (Resource*) o->front())->getIdentifier() << "'" << std::endl;
	}

	for (int i = 0; i < o->size(); i++) {
		resourceUses.push_back(o->at(i)->use());
		o->at(i)->setupMesh(o->at(i)->getMeshes()->begin()->second);
		glslMesh *tmp = new glslMesh();
		tmp -> VAO = o->at(i)->getMeshes()->begin()->second->VAO;
		tmp -> num_indices = o->at(i)->getMeshes()->begin()->second->numIndices;
		tmp -> hasBounds = true;
		tmp -> aabbMin = o->at(i)->getMeshes()->begin()->second->aabbMin;
		tmp -> aabbMax = o->at(i)->getMeshes()->begin()->second->aabbMax;

        OBDMesh *tempMesh = new OBDMesh(tmp, material);
		tempMesh -> setMaterialName(m -> getResource()->begin()->first);
		tempMesh -> setBoundingBox(o -> at(i)->getMeshes()->begin()->second->aabbMin, o->at(i)->getMeshes()->begin()->second->aabbMax);

        tempMesh -> getFirstNode()->setParent(scaleNode);
        scaleNode -> addChild(tempMesh->getFirstNode());

		// Only the first one is seen
		tempMesh -> setActive(i == 0);

		frames -> push_back(tempMesh);
		o->at(i)->freeGeometry();
	}

    p -> addChild(this);
}

OBDAnimation::~OBDAnimation() {
	for (std::vector<OBDMesh*>::iterator it = frames->begin(); it != frames->end(); ++it) {
		delete *it;
	}
	delete frames;
	frames = nullptr;

	// Shared by all the frames
	delete material;
	material = nullptr;

	// The resources themselves belong to the resource manager
	delete objects;
	objects = nullptr;
}

void OBDAnimation::updateFrame() {
	if (getActive() && numberOfFrames > 0){
		// Disable the current frame and enable the next one.
		frames -> at(currentFrame) -> setActive(false);
		frames -> at(nextFrame) -> setActive(true);
		currentFrame = nextFrame;
		// Increase the frame
		nextFrame++;
		// Last frame reached, reset.
		if (nextFrame >= numberOfFrames) nextFrame = 0;
	}
}

void OBDAnimation::update(f32 milliseconds) {
	if (numberOfFrames == 0 || !getActive() || milliseconds <= 0 || framesPerSecond <= 0) return;

	// Whole turns do not change anything
	pending = std::fmod(pending + milliseconds * framesPerSecond / 1000, (f32) numberOfFrames);
	const i32 due = (i32) pending;
	if (due == 0) return;

	const f32 rest = pending - due;
	setCurrentFrame((currentFrame + due) % numberOfFrames);
	nextFrame = (currentFrame + 1) % numberOfFrames;
	pending = rest;
}

void OBDAnimation::setFramesPerSecond(f32 f) {
	framesPerSecond = f;
}

f32 OBDAnimation::getFramesPerSecond() {
	return framesPerSecond;
}

void OBDAnimation::setActive(bool a){
	const bool changes = a != getActive();
	OBDEntity::setActive(a);
	if (!changes) return;
	// When deactivating an animation, reset it.
	if (numberOfFrames > 0) setCurrentFrame(0);
}

void OBDAnimation::setCurrentFrame(i32 nFrame){
	// Make sure the desired frame is within the limits.
	if (nFrame < 0 || nFrame >= numberOfFrames) {
		throw OBDError("la animacion no tiene el fotograma " + std::to_string(nFrame) + ": tiene " + std::to_string(numberOfFrames));
	}
	// Deactivate the current frame
	frames -> at(currentFrame) -> setActive(false);
	// Jump to the desired frame and nebale it.
	currentFrame = nFrame;
	nextFrame = nFrame;
	pending = 0;
	frames -> at(currentFrame) -> setActive(true);
}

i32 OBDAnimation::getCurrentFrame(){
	return currentFrame;
}

i32 OBDAnimation::getNumberOfFrames(){
	return numberOfFrames;
}

OBDMaterial *OBDAnimation::getMaterial() {
	return material;
}

aabb::AABB OBDAnimation::getBoundingBox() {
	if (frames->empty()) {
		const glm::vec3 position(getWorldMatrix()[3]);
		return aabb::AABB(position, position);
	}
	return frames->at(currentFrame)->getBoundingBox();
}

bool OBDAnimation::isSelectable() {
	return OBDSelectable::isSelectable() && !frames->empty();
}
