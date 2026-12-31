#include "OBDEngine.h"

#include <chrono>

#include "ResourceManager/ResourceOBJ.h"
#include "ResourceManager/ResourceGLSL.h"

TCache TEntity::cache = TCache();

OBDEngine::OBDEngine() {
    rootNode = new TNode();

    // Create default layers
    clSceneNode = new OBDSceneNode(rootNode);
    defaultSceneNode = new OBDSceneNode(rootNode);

    // Resource Manager
    OBDManager = new ResourceManager();
}

OBDEngine::~OBDEngine() {
    End();
}

void OBDEngine::Init(i32 sW, i32 sH) {
	windowWidth = sW;
	windowHeight = sH;
	TEntity::cache.setScreenSize(glm::vec2(sW, sH));

	// Viewport. The one of OpenGL already has the size of the window
	viewport = glm::vec4(0.0f, 0.0f, windowWidth, windowHeight);

	// Black background
	glClearColor(0.0f, 0.0f, 0.0f, 0.0f);

    // Enable depth test
    glEnable(GL_DEPTH_TEST);

    // Accept fragment if it closer to the camera than the former one
    glDepthFunc(GL_LESS);

    // Enable textures
	glEnable(GL_TEXTURE_2D);

	// Cull triangles which normal is not towards the camera
	glEnable(GL_CULL_FACE);

    //Backface culling
    glCullFace(GL_BACK);
    glPolygonMode(GL_FRONT, GL_FILL);
	
	// Enable blending
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	//Antialiasing
	glEnable(GL_MULTISAMPLE);
}

void OBDEngine::End() {
    if (rootNode == nullptr) return;

    // Cameras, lights and the rest of created objects belong to the caller
    delete clSceneNode;
    delete defaultSceneNode;

    for (std::vector<TNode*>::iterator it = shaderNodes.begin(); it != shaderNodes.end(); ++it) {
        delete *it;
    }
    shaderNodes.clear();

    delete rootNode;
    rootNode = nullptr;
    clSceneNode = defaultSceneNode = nullptr;

    // Programs added with registerShaderProgram belong to the caller
    shaderPrograms.clear();
    for (std::vector<OBDShaderProgram*>::iterator it = ownedPrograms.begin(); it != ownedPrograms.end(); ++it) {
        delete *it;
    }
    ownedPrograms.clear();

    // Whatever outlives the engine can only be deleted: its resources are gone
    pendingTextures.clear();
    delete OBDManager;
    OBDManager = nullptr;
}

void OBDEngine::draw() {
    if (rootNode == nullptr) return;

    glUseProgram(TEntity::cache.getID(OBDEnums::OpenGLIDs::CURRENT_PROGRAM_ID));

    // Clear the screen
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	//Async
	OBDManager->Update();
	setLoadedTextures();

    // Draw our tree. The cache is shared with other engines
    TEntity::cache.setScreenSize(glm::vec2(windowWidth, windowHeight));
    TEntity::cache.beginFrame();
    rootNode -> draw();
    TEntity::cache.endFrame();
}

#ifdef USEVIDEO
void OBDEngine::InitVideoSystem(){
	avformat_network_init();
}
#endif

OBDLight* OBDEngine::createLight(OBDColor color, f32 intensity, f32 ambient, f32 attenuation) {
    OBDLight* lightNode = new OBDLight(clSceneNode, color, intensity, ambient, attenuation);
    return lightNode;
}

OBDLight* OBDEngine::createLight(OBDSceneNode *node, OBDColor color, f32 intensity, f32 ambient, f32 attenuation) {
    OBDLight *light = new OBDLight(node, color, intensity, ambient, attenuation);
    registerLight(light);
    return light;
}

OBDCamera* OBDEngine::createCamera(f32 far, f32 fov) {
    OBDCamera* cameraNode = new OBDCamera(clSceneNode, windowWidth, windowHeight, far, fov);
    cameraNode->getCameraEntity()->followWindow();
    return cameraNode;
}

OBDSceneNode* OBDEngine::createSceneNode() {
    return new OBDSceneNode(defaultSceneNode);
}

OBDSceneNode* OBDEngine::createSceneNode(OBDSceneNode* layer) {
    return new OBDSceneNode(layer);
}

ResourceMTL *OBDEngine::getDefaultMaterials(ResourceOBJ *obj, std::string mesh) {
    const std::string path = obj->getDefaultMaterialPath();
    if (path != "") return (ResourceMTL*)OBDManager->getResource(path, true);
    std::cerr << "Aviso: el modelo '" << mesh << "' no tiene mtllib: sus materiales son blancos" << std::endl;
    return nullptr;
}

OBDObject* OBDEngine::createObject(u32 id, std::string mesh, bool autoload) {
    ResourceOBJ *obj = (ResourceOBJ*)OBDManager->getResource(mesh, true);
    ResourceMTL *mtl = getDefaultMaterials(obj, mesh);
    std::unique_ptr<OBDObject> tempObject(new OBDObject(defaultSceneNode, id, obj, mtl));
	if (autoload) loadObjectTexturesFromMTL(tempObject.get(), mtl, true);
    return tempObject.release();
}

OBDObject* OBDEngine::createObject(OBDSceneNode* layer, u32 id, std::string mesh, bool autoload) {
    ResourceOBJ *obj = (ResourceOBJ*)OBDManager->getResource(mesh, true);
    ResourceMTL *mtl = getDefaultMaterials(obj, mesh);
    std::unique_ptr<OBDObject> tempObject(new OBDObject(layer, id, obj, mtl));
	if (autoload) loadObjectTexturesFromMTL(tempObject.get(), mtl, true);
    return tempObject.release();
}

OBDAnimation* OBDEngine::createAnimation(std::vector<std::string> objects, std::string material, bool autoload) {
	std::unique_ptr<std::vector<ResourceOBJ*>> objs(new std::vector<ResourceOBJ*>());
	objs->reserve(objects.size());
	for (int i = 0; i< objects.size(); i++) {
		ResourceOBJ *obj = (ResourceOBJ*)OBDManager->getResource(objects[i], true);
		objs->push_back(obj);
	}
    ResourceMTL *mtl = (ResourceMTL*)OBDManager->getResource(material, true);

	std::unique_ptr<OBDAnimation> tempAnim(new OBDAnimation(defaultSceneNode, objs.release(), mtl));
	if (autoload) loadAnimationTexturesFromMTL(tempAnim.get(), mtl, true);
    return tempAnim.release();
}

OBDAnimation* OBDEngine::createAnimation(OBDSceneNode* layer, std::vector<std::string> objects, std::string material, bool autoload) {
	std::unique_ptr<std::vector<ResourceOBJ*>> objs(new std::vector<ResourceOBJ*>());
	objs->reserve(objects.size());
	for (int i = 0; i< objects.size(); i++) {
		ResourceOBJ *obj = (ResourceOBJ*)OBDManager->getResource(objects[i], true);
		objs->push_back(obj);
	}
    ResourceMTL *mtl = (ResourceMTL*)OBDManager->getResource(material, true);
	
	std::unique_ptr<OBDAnimation> tempAnim(new OBDAnimation(layer, objs.release(), mtl));
	if (autoload) loadAnimationTexturesFromMTL(tempAnim.get(), mtl, true);
    return tempAnim.release();
}

OBDTerrain *OBDEngine::createTerrain(std::string heightMap, f32 y_offset, f32 y_scale, i32 step) {
	return new OBDTerrain(defaultSceneNode, heightMap, y_offset, y_scale, step);
}

OBDTerrain *OBDEngine::createTerrain(OBDSceneNode* layer, std::string heightMap, f32 y_offset, f32 y_scale, i32 step) {
	return new OBDTerrain(layer, heightMap, y_offset, y_scale, step);
}

OBDParticleSystem* OBDEngine::createParticleSystem(OBDSceneNode* layer, glm::vec3 pos) {
    return new OBDParticleSystem(layer, pos);
}

OBDParticleSystem* OBDEngine::createParticleSystem(OBDSceneNode* layer, OBDShaderProgram *p, glm::vec3 pos) {
    return new OBDParticleSystem(layer, p, pos);
}

OBDBillboard* OBDEngine::createBillboard(OBDSceneNode* layer, OBDShaderProgram *p, glm::vec3 pos, glm::vec2 size) {
    return new OBDBillboard(layer, p, pos, size);
}

#ifdef USEVIDEO
OBDVideo* OBDEngine::createVideo(OBDSceneNode *layer, OBDShaderProgram *p, std::string path){
	return new OBDVideo(layer, p, path);
}
#endif

OBDImage* OBDEngine::createImage(OBDSceneNode *layer, OBDShaderProgram *p, std::string path){
	ResourceIMG *s = (ResourceIMG*)OBDManager->getResource(path, true);
	return new OBDImage(layer, p, s);
}

OBDSkybox* OBDEngine::createSkybox(OBDSceneNode* layer, OBDShaderProgram* program, std::vector<std::string> textures) {
	std::vector<ResourceIMG*> images;
	for (int i = 0; i < textures.size(); i++){
		images.push_back((ResourceIMG*)OBDManager->getResource(textures[i], true));
	}
    return new OBDSkybox(layer, program, images);
}

OBDShaderProgram *OBDEngine::createShaderProgram(std::string programName, std::string vs, std::string fs) {
	ResourceGLSL *s1 = (ResourceGLSL*)OBDManager->getResource(vs, true);
	ResourceGLSL *s2 = (ResourceGLSL*)OBDManager->getResource(fs, true);
	OBDShaderProgram *p = new OBDShaderProgram(s1, s2);
	ownedPrograms.push_back(p);
    registerShaderProgram(programName, p);
    return p;
}

OBDMaterial *OBDEngine::createMaterial(std::string path, std::string name) {
	ResourceMTL *s = (ResourceMTL*)OBDManager->getResource(path, true);
	return new OBDMaterial(s, name);
}

OBDTexture *OBDEngine::createTexture(OBDEnums::TextureTypes t, std::string fs) {
	ResourceIMG *s = (ResourceIMG*)OBDManager->getResource(fs, true);
	return new OBDTexture(t, s);
}

OBDSceneNode *OBDEngine::createShaderedSceneNode(std::string sN, std::string vs, std::string fs) {
	ResourceGLSL *s1 = (ResourceGLSL*)OBDManager->getResource(vs, true);
	ResourceGLSL *s2 = (ResourceGLSL*)OBDManager->getResource(fs, true);
	OBDShaderProgram *p = new OBDShaderProgram(s1, s2);
	ownedPrograms.push_back(p);
    registerShaderProgram(sN, p);
	TNode *t = new TNode(new TShaderSwapper(p->getShaderProgram()), rootNode);
	shaderNodes.push_back(t);
	return new OBDSceneNode(t);
}

OBDSceneNode *OBDEngine::createShaderedSceneNode(OBDSceneNode *pa, std::string sN, std::string vs, std::string fs) {
	ResourceGLSL *s1 = (ResourceGLSL*)OBDManager->getResource(vs, true);
	ResourceGLSL *s2 = (ResourceGLSL*)OBDManager->getResource(fs, true);
	OBDShaderProgram *p = new OBDShaderProgram(s1, s2);
	ownedPrograms.push_back(p);
    registerShaderProgram(sN, p);
	TNode *t = new TNode(new TShaderSwapper(p->getShaderProgram()), pa->getLastNode());
	shaderNodes.push_back(t);
	return new OBDSceneNode(t);
}

void OBDEngine::loadObjectTexturesFromMTL(OBDObject *obj, ResourceMTL *mtl, bool sync) {
	obj->textureLoader = [this, obj, sync](ResourceMTL *other) { loadObjectTexturesFromMTL(obj, other, sync); };
	if (mtl == nullptr) return;
	for (std::map<std::string, OBDMaterial*>::iterator it = obj->getMaterials()->begin(); it != obj->getMaterials()->end(); ++it) {
		loadTextures(it->second, mtl, sync);
	}
}

void OBDEngine::loadAnimationTexturesFromMTL(OBDAnimation *obj, ResourceMTL *mtl, bool sync) {
	loadTextures(obj->getMaterial(), mtl, sync);
}

void OBDEngine::loadTextures(OBDMaterial *material, ResourceMTL *mtl, bool sync) {
	std::map<std::string, ResourceMaterial*>::iterator resource = mtl->getResource()->find(material->getMaterialName());
	if (resource == mtl->getResource()->end()) return;

	loadTexture(material, OBDEnums::TextureTypes::TEXTURE_DIFFUSE, resource->second->diffuseTextureMap, sync);
	loadTexture(material, OBDEnums::TextureTypes::TEXTURE_OCLUSIONS, resource->second->ambientOclusionsTextureMap, sync);
	loadTexture(material, OBDEnums::TextureTypes::TEXTURE_SPECULAR, resource->second->specularTextureMap, sync);
	loadTexture(material, OBDEnums::TextureTypes::TEXTURE_ALPHA, resource->second->alphaTextureMap, sync);
}

void OBDEngine::loadTexture(OBDMaterial *material, OBDEnums::TextureTypes type, std::string path, bool sync) {
	if (path == "") return;

	ResourceIMG *image = (ResourceIMG*)OBDManager->getResource(path, sync);
	if (image != nullptr) {
		material->setTexture(new OBDTexture(type, image));
	} else {
		PendingTexture p = {material->getLife(), material, type, path, material->getTexture(type), OBDManager->reserve(path)};
		pendingTextures.push_back(p);
	}
}

void OBDEngine::setLoadedTextures() {
	// Sending an image to the GPU takes time: if many of them arrive together, the rest wait for the next frame
	const std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
	const std::chrono::milliseconds limit(4);
	bool any = false;
	for (std::vector<PendingTexture>::iterator it = pendingTextures.begin(); it != pendingTextures.end();) {
		if (!it->life.expired() && it->material->getTexture(it->type) == it->previous) {
			ResourceIMG *image = (ResourceIMG*)OBDManager->getLoadedResource(it->path);
			if (image == nullptr || (any && std::chrono::steady_clock::now() - start > limit)) {
				++it;
				continue;
			}
			it->material->setTexture(new OBDTexture(it->type, image));
			any = true;
		}
		it = pendingTextures.erase(it);
	}
}

void OBDEngine::registerLight(OBDLight* lightNode) {
    if (lightNode->getFirstNode()->getParent() != clSceneNode->getLastNode()) clSceneNode->addChild(lightNode->getFirstNode());
}

void OBDEngine::registerCamera(OBDCamera* cameraNode) {
    if (cameraNode->getFirstNode()->getParent() != clSceneNode->getLastNode()) clSceneNode->addChild(cameraNode->getFirstNode());
    cameraNode->getCameraEntity()->followWindow();
}

void OBDEngine::registerShaderProgram(std::string programName, OBDShaderProgram *r) {
    OBDShaderProgram *&registered = shaderPrograms[programName];
    if (registered != nullptr && registered != r) {
        std::cerr << "Aviso: el nombre '" << programName << "' pasa a ser de otro programa de shaders" << std::endl;
    }
    registered = r;
}

void OBDEngine::setCurrentShaderProgram(std::string programName) {
    OBDShaderProgram *program = getRegisteredShaderProgram(programName);
    TEntity::cache.setAllIDs(program -> getParamIDs());
    TEntity::cache.setID(OBDEnums::OpenGLIDs::CURRENT_PROGRAM_ID, program -> getShaderProgram());
}

void OBDEngine::setWindowSize(i32 w, i32 h) {
	// Minimized
	if (w <= 0 || h <= 0) return;

	windowWidth = w;
	windowHeight = h;
	viewport = glm::vec4(0.0f, 0.0f, windowWidth, windowHeight);
	TEntity::cache.setScreenSize(glm::vec2(w, h));
	glViewport(0, 0, w, h);
}

void OBDEngine::setFrustumCulling(bool f) {
	TEntity::cache.setFrustumCulling(f);
}

bool OBDEngine::getFrustumCulling() {
	return TEntity::cache.getFrustumCulling();
}

void OBDEngine::setMeshSorting(bool s) {
	TEntity::cache.setMeshSorting(s);
}

bool OBDEngine::getMeshSorting() {
	return TEntity::cache.getMeshSorting();
}

void OBDEngine::setClearColor(OBDColor c) {
	glClearColor(c.r, c.g, c.b, c.a);
}

glm::vec3 OBDEngine::getWorldCoordinatesFromScreen(glm::vec3 screen) {
    screen.y = windowHeight - screen.y; //Invert y
    return glm::unProject(screen, *TEntity::cache.getViewMatrix(), *TEntity::cache.getProjectionMatrix(), viewport);
}
 
glm::vec3 OBDEngine::getScreenPositionFromWorld(glm::vec3 world) {
    glm::vec3 screen = glm::project(world, *TEntity::cache.getViewMatrix(), *TEntity::cache.getProjectionMatrix(), viewport);
    screen.y = windowHeight - screen.y; //Invert y
    return screen;
}

glm::vec3 OBDEngine::getScreenCoordinatesFromWorld(glm::vec3 world) {
    glm::vec3 screen = getScreenPositionFromWorld(world);
    screen.y = windowHeight - screen.y;
    return screen;
}

OBDLine OBDEngine::getRaycastFromScreenCoordinates(glm::vec2 screen) {
    OBDLine l;
    l.start = getWorldCoordinatesFromScreen(glm::vec3(screen.x, screen.y, 0));
    l.end = getWorldCoordinatesFromScreen(glm::vec3(screen.x, screen.y, 1));
    return l;
}

TNode* OBDEngine::getRootNode() {
    return rootNode;
}

OBDSceneNode* OBDEngine::getDefaultLayer() {
    return defaultSceneNode;
}

std::vector<OBDSelectable*> OBDEngine::getCollisions(OBDLine line) {
    if (rootNode == nullptr) return std::vector<OBDSelectable*>();
    return OBDSceneNode::getCollisions(rootNode, line);
}

ResourceManager *OBDEngine::getResourceManager() {
	return OBDManager;
}

OBDShaderProgram *OBDEngine::getRegisteredShaderProgram(std::string sN) {
	auto it = shaderPrograms.find(sN);
	if (it == shaderPrograms.end()) throw OBDError("no hay ningun programa de shaders con el nombre '" + sN + "'");
	return it->second;
}