#ifndef RAMAENGINE_H
#define RAMAENGINE_H

#include "OBDTypes.h"
#include "OBDEnums.h"

#include "OBDAnimation.h"
#include "OBDBillboard.h"
#include "OBDCamera.h"
#include "OBDColor.h"
#include "OBDImage.h"
#include "OBDLight.h"
#include "OBDMaterial.h"
#include "OBDObject.h"
#include "OBDParticleSystem.h"
#include "OBDSceneNode.h"
#include "OBDShaderProgram.h"
#include "OBDSkybox.h"
#include "OBDTerrain.h"
#include "OBDTexture.h"
#include "OBDVideo.h"

#include "ResourceManager/ResourceManager.h"
#include "Graphics/TNode.h"
#include "Graphics/TShaderSwapper.h"

class OBDEngine {
    public:
        /**
         * @brief Construct a new OBDEngine object
         * 
         */
        OBDEngine();

        /**
         * @brief Destroy the OBDEngine object
         * 
         */
        ~OBDEngine();

        /**
         * @brief initialize the engine
         * 
         * @param screenWidth 
         * @param screenHeight 
         */
        void Init(i32 screenWidth, i32 screenHeight);

        /**
         * @brief Free everything that belongs to the engine, as its destructor does. Call it if the OpenGL context is
         * going to be destroyed before the engine. Afterwards the engine can only be deleted
         * 
         */
        void End();

        /**
         * @brief draw the scene
         * 
         */
        void draw();

#ifdef USEVIDEO
		/**
		 * @brief 
		 * 
		 */
		void InitVideoSystem();
#endif

        /**
         * @brief create a new scenenode
         * 
         * @return OBDSceneNode* new scenenode
         */
        OBDSceneNode* createSceneNode();

        /**
         * @brief create a new scene node under the chosen parent.
         * 
         * @param parent
         * @return OBDSceneNode* new scenenode
         */
        OBDSceneNode* createSceneNode(OBDSceneNode*);

        /**
         * @brief Create a Light object
         * 
         * @param color 
         * @param intensity 
         * @param ambient 
         * @param attenuation 
         * @return OBDLight* 
         */
        OBDLight* createLight(OBDColor color, f32 intensity, f32 ambient, f32 attenuation);

        /**
         * @brief The same, following a node: its position and direction are the ones in the node, and it is off
         * while the node is hidden. It reaches the whole scene too
         * 
         */
        OBDLight* createLight(OBDSceneNode *, OBDColor color, f32 intensity, f32 ambient, f32 attenuation);

        /**
         * @brief Create a Camera object
         * 
         * @param far 
         * @param fov 
         * @return OBDCamera* 
         */
        OBDCamera* createCamera(f32 far, f32 fov);
        
        /**
         * @brief Create a 3d Object. If its file has no mtllib, it is white: see OBDObject::setMaterials
         * 
         * @param id
         * @param path
         * @param autoload whether to load the textures of its materials too. If not, it has no textures until the
         * application calls loadObjectTexturesFromMTL
         * @return OBDObject* 
         */
        OBDObject* createObject(u32, std::string, bool);
        
        /**
         * @brief create a 3d object
         * 
         * @param parent
         * @param id
         * @param path
         * @param autoload as in the previous one
         * @return OBDObject* 
         */
        OBDObject* createObject(OBDSceneNode*, u32, std::string, bool);

        /**
         * @brief create a new animation
         * 
         * @param vector of objects
         * @param material
         * @param autoload
         * @return OBDAnimation* 
         */
        OBDAnimation* createAnimation(std::vector<std::string>, std::string, bool);
        
        /**
         * @brief create a new animation
         * 
         * @param parent
         * @param vector of objects
         * @param material
         * @param autoload
         * @return OBDAnimation* 
         */
        OBDAnimation* createAnimation(OBDSceneNode*, std::vector<std::string>, std::string, bool);

		/**
		 * @brief Create a Terrain object
		 * @param terrain path
		 * @param step pixels between two vertices. It changes the detail, not the size. See OBDTerrain
		 * @return OBDTerrain* 
		 */
		OBDTerrain *createTerrain(std::string, f32 y_offset, f32 y_scale, i32 step);

		/**
		 * @brief Create a Terrain object
		 * @param terrain path
		 * @param step pixels between two vertices. It changes the detail, not the size. See OBDTerrain
		 * @return OBDTerrain* 
		 */
		OBDTerrain *createTerrain(OBDSceneNode*, std::string, f32 y_offset, f32 y_scale, i32 step);

        /**
         * @brief Create a system of particles, without emitter: call its createEmiter or setEmiter, and its
         * update in each frame
         * 
         * @param scene node with the shader of the particles. See createShaderedSceneNode
         * @param position of the emitter
         * @return OBDParticleSystem* 
         */
        OBDParticleSystem* createParticleSystem(OBDSceneNode*, glm::vec3);

        /**
         * @brief The same, but the particles have their own program, so they can hang from any node, as the billboards,
         * images, videos and skyboxes
         * 
         */
        OBDParticleSystem* createParticleSystem(OBDSceneNode*, OBDShaderProgram *, glm::vec3);

        /**
         * @brief create a new billboard
         * @param a 
         * @param c 
         */
        OBDBillboard* createBillboard(OBDSceneNode*, OBDShaderProgram *, glm::vec3, glm::vec2);

#ifdef USEVIDEO
        /**
         * @brief create a new video
         * @param  parent
         * @param  shader
         * @param  path
         */
        OBDVideo* createVideo(OBDSceneNode*, OBDShaderProgram *, std::string);
#endif

        /**
         * @brief create a new image
         * 
         * @param parent
         * @param shader
         * @param path
         */
        OBDImage* createImage(OBDSceneNode*, OBDShaderProgram *, std::string);

        /**
         * @brief Create a Skybox object
         * 
         * @param texture 
         * @return OBDSkybox* new skybox
         */
        OBDSkybox* createSkybox(OBDSceneNode*, OBDShaderProgram*, std::vector<std::string>);

        /**
         * @brief Create a Shader Program object
         * 
         * @param path
         * @param fragment shader
         * @param vertex shader
         * @return OBDShaderProgram* 
         */
        OBDShaderProgram *createShaderProgram(std::string, std::string, std::string);

		/**
		 * @brief Create a Material object
		 * @path
		 * @name
		 * @return OBDMaterial* new material
		 */
		OBDMaterial *createMaterial(std::string, std::string);

		/**
		 * @brief Create a Texture object
		 * 
		 * @return OBDTexture* 
		 */
		OBDTexture *createTexture(OBDEnums::TextureTypes, std::string);

		/**
		 * @brief Create a node whose entities are drawn with another program. It hangs from the root, so the default
		 * layer does not move it, hide it or find its objects. See getCollisions
		 * 
		 * @param sN name of the program
		 * @param vs path of the vertex shader
		 * @param fs path of the fragment shader
		 * @return OBDSceneNode* 
		 */
		OBDSceneNode* createShaderedSceneNode(std::string sN, std::string vs, std::string fs);

		/**
		 * @brief Create a Overall Scene Node object
		 * 
		 * @return OBDSceneNode* 
		 */
		OBDSceneNode* createShaderedSceneNode(OBDSceneNode *p, std::string sN, std::string vs, std::string fs);

        /**
         * @brief load a material from an object
         * 
         * @param object
         * @param mtl file
         * @param whether to wait for the images. If not, it is drawn without each texture until draw()
         * finds that its image is loaded
         */
        void loadObjectTexturesFromMTL(OBDObject *, ResourceMTL *m, bool = true);

        /**
         * @brief load a material from an animation
         * 
         * @param object
         * @param mtl file
         * @param whether to wait for the images. If not, it is drawn without each texture until draw()
         * finds that its image is loaded
         */
        void loadAnimationTexturesFromMTL(OBDAnimation *, ResourceMTL *m, bool = true);

        /**
         * @brief use a camera that was not created with createCamera for the whole scene, wherever it was, and
         * adapt it to the window. It still belongs to the caller
         * 
         * @param rec camera to register
         */
        void registerCamera(OBDCamera* rec);

        /**
         * @brief make a light that was not created with createLight reach the whole scene: in any other node it only
         * reaches what is drawn after it. It still follows the node where it was created, and belongs to the caller
         * 
         * @param lightNode 
         */
        void registerLight(OBDLight* lightNode);

        /**
         * @brief give a name to a shader program, which still belongs to the caller. If the name was in use, it is now the
         * one of this program, but whatever already used the other one goes on with it: also the scene, until
         * setCurrentShaderProgram is called. The same happens with the ones that the engine creates
         * 
         * @param shader name
         * @param shaderProgram shader 
         */
        void registerShaderProgram(std::string, OBDShaderProgram *);

        /**
         * @brief Set the current shader program to use. If nothing has that name, it throws an OBDError
         * @param program
         */
        void setCurrentShaderProgram(std::string);

		/**
		 * @brief Call it when the window changes its size. It also changes the viewport of OpenGL, the
		 * proportions of the cameras (but the ones whose sides were set by hand) and the images
		 * @param width in pixels, as glfwGetFramebufferSize gives it
		 * @param height in pixels
		 */
		void setWindowSize(i32, i32);

        /**
         * @brief Set the Clean Color object
         * @param color
         */
        void setClearColor(OBDColor);

        /**
         * @brief Skip the meshes that are out of the view of the camera. Enabled by default. It never
         * applies to the nodes with their own shader; for a default shader that moves the vertices,
         * use TMesh::setCullable. It is shared by every engine.
         * 
         */
        void setFrustumCulling(bool);

        /**
         * @brief Whether the meshes out of the view are skipped.
         * 
         */
        bool getFrustumCulling();

        /**
         * @brief Draw together the meshes with the same material, and the ones with an alpha texture
         * after the opaque ones. Enabled by default. Disable it to draw them in the order of the tree,
         * for example if the default shader makes meshes transparent without an alpha texture. It is
         * shared by every engine.
         * 
         */
        void setMeshSorting(bool);

        /**
         * @brief Whether the meshes with the same material are drawn together.
         * 
         */
        bool getMeshSorting();

        /**
         * @brief get the root of the tree
         * 
         * @return TNode* 
         */
        TNode* getRootNode();

        /**
         * @brief returns the default scenenode
         * 
         */
        OBDSceneNode* getDefaultLayer();

        /**
         * @brief Get the objects, animations and terrains of the whole scene that a line touches, whatever node they are in. See
         * OBDSceneNode::getCollisions
         * 
         * @param line in coordinates of the world. See getRaycastFromScreenCoordinates
         * @return the objects, animations and terrains, from the closest to the start of the line to the farthest
         */
        std::vector<OBDSelectable*> getCollisions(OBDLine);

        /**
         * @brief Get World Coordinates From Screen
         * 
         * @return glm::vec3 
         */
        glm::vec3 getWorldCoordinatesFromScreen(glm::vec3);

        /**
         * @brief Where a point of the world is on the screen, in pixels from the top left corner, with the camera of the
         * last draw. It is the opposite of getWorldCoordinatesFromScreen
         * 
         * @return glm::vec3 its z is the depth, from 0 to 1 if it is between the near and the far planes
         */
        glm::vec3 getScreenPositionFromWorld(glm::vec3);

        /**
         * @brief The same, but Y starts at the bottom, unlike in the rest of functions
         * 
         * @return glm::vec3 
         */
        __attribute__((deprecated("use getScreenPositionFromWorld, with Y from the top"))) glm::vec3 getScreenCoordinatesFromWorld(glm::vec3);

        /**
         * @brief Get World Coordinates From Screen
         * 
         * @return glm::vec3 
         */
        OBDLine getRaycastFromScreenCoordinates(glm::vec2);

		/**
		 * @brief Get the Resource Manager object
		 * 
		 * @return ResourceManager* 
		 */
		ResourceManager *getResourceManager();

		/**
		 * @brief Get the Shader Program object
		 * 
		 * @return OBDShaderProgram* 
		 */
		OBDShaderProgram *getRegisteredShaderProgram(std::string);
    private:
        ResourceManager *OBDManager;
        //Root
        TNode* rootNode;

        // Default layers/scenenodes
        OBDSceneNode *clSceneNode;
        OBDSceneNode *defaultSceneNode;

        // Registers
        std::map<std::string, OBDShaderProgram*> shaderPrograms;

        // Programs created by the engine, which owns them even if their name was already registered
        std::vector<OBDShaderProgram*> ownedPrograms;

        // Textures whose image is still loading. The material may be destroyed in the meantime
        struct PendingTexture {
            std::weak_ptr<bool> life;
            OBDMaterial *material;
            OBDEnums::TextureTypes type;
            std::string path;
            // The one it had: if it changes, the pending one is discarded
            OBDTexture *previous;
            // The image is not freed between its load and setLoadedTextures
            std::shared_ptr<void> reserve;
        };
        std::vector<PendingTexture> pendingTextures;

        void loadTexture(OBDMaterial *, OBDEnums::TextureTypes, std::string, bool);
        void loadTextures(OBDMaterial *, ResourceMTL *, bool);
        // The ones that the model asks for, or nullptr if it does not
        ResourceMTL *getDefaultMaterials(ResourceOBJ *, std::string path);
        void setLoadedTextures();

        // Shader swapper nodes, owned by the engine
        std::vector<TNode*> shaderNodes;

		glm::vec4 viewport;

        i32 windowWidth;
        i32 windowHeight;
};

#endif