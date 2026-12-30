#ifndef OBDSCENENODE_H
#define OBDSCENENODE_H

#include "OBDEntity.h"

#include "Graphics/TTransform.h"

class OBDSelectable;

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
		 * @brief The same as getCollisions, but only with what hangs directly from this node
		 * 
		 * @param line in coordinates of the world
		 * @return their identifiers
		 */
		std::vector<u32> getCollisionID(OBDLine);

		/**
		 * @brief Get the objects, animations and terrains that hang from this node, or from any node below it, and are touched by
		 * a line. See OBDSelectable::isTouched
		 * between its two ends. The hidden ones, because of themselves or of any node above, and the ones with 0 as
		 * identifier, are ignored. See also OBDEngine::getCollisions
		 * 
		 * @param line in coordinates of the world
		 * @return the objects, animations and terrains, from the closest to the start of the line to the farthest
		 */
		std::vector<OBDSelectable*> getCollisions(OBDLine);

		/**
		 * @brief The same, from any node
		 * 
		 */
		static std::vector<OBDSelectable*> getCollisions(TNode*, OBDLine);

};

#endif