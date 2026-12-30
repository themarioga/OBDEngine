#ifndef OBDSCENENODE_H
#define OBDSCENENODE_H

#include "OBDEntity.h"

#include "Graphics/TTransform.h"

class OBDObject;

class OBDSceneNode : public OBDEntity {
    public:
        /**
         * @brief create a new scene node
         * 
         * @param parent 
         */
        OBDSceneNode(TNode*);

        /**
         * @brief create a new scene node as a child of a given scene node
         * 
         * @param parent 
         */
        OBDSceneNode(OBDSceneNode*);

        /**
         * @brief Destroy the OBDSceneNode object
         * 
         */
        virtual ~OBDSceneNode();

        /**
         * @brief add a child to this scenenode children list
         * 
         */
        void addChild(OBDEntity *);

        /**
         * @brief add a child to this scenenode children list
         * 
         */
        void addChild(TNode *);

		/**
		 * @brief reset this node's model matrix
		 * 
		 */
		void refreshModelMatrix(glm::mat4);

		/**
		 * @brief The same as getCollisions, but only with the objects that hang directly from this node
		 * 
		 * @param line in coordinates of the world
		 * @return their identifiers
		 */
		std::vector<u32> getCollisionID(OBDLine);

		/**
		 * @brief Get the objects that hang from this node, or from any node below it, whose box is touched by a line
		 * between its two ends. The hidden ones, because of themselves or of any node above, and the ones with 0 as
		 * identifier, are ignored. See also OBDEngine::getCollisions
		 * 
		 * @param line in coordinates of the world
		 * @return the objects, from the closest to the start of the line to the farthest
		 */
		std::vector<OBDObject*> getCollisions(OBDLine);

		/**
		 * @brief The same, from any node
		 * 
		 */
		static std::vector<OBDObject*> getCollisions(TNode*, OBDLine);

    private:
        std::vector<OBDEntity*> children;
};

#endif