#ifndef TNODE_H
#define TNODE_H

#include "TEntity.h"

class OBDEntity;

class TNode {
    public:
        /**
         * @brief Construct a new TNode object
         * 
         */
        TNode();

        /**
         * @brief Construct a new TNode oject and attach a new Entity to it.
         * 
         */
        TNode(TEntity*);

        /**
         * @brief Construct a new TNode object and attach a new Entity to it. After that, give it a parent.
         * 
         * @param TEntity entity for the node
         * @param TNode parent.
         */
        TNode(TEntity*, TNode*);

        /**
         * @brief Destroy the TNode object and its entity. Its children are not destroyed, only
         * detached: every node must be deleted by whoever created it.
         * 
         */
        ~TNode();

        /**
         * @brief add a child to this node's children list, detaching it from its previous parent.
         * This node does not take ownership of the child.
         * 
         * @param TNode new child
         */
        void addChild(TNode*);

        /**
         * @brief detach a child from this node. The child is not destroyed.
         * 
         * @param TNode node to remove.
         */
        void removeChild(TNode*);

        /**
         * @brief recursively call all children's draw function
         * 
         */
        void draw();

        /**
         * @brief Give this node a new entity, destroying the previous one.
         * 
         * @param TEntity new entity
         */
        void setEntity(TEntity*);

        /**
         * @brief destroy this node's entity
         */
        void removeEntity();

        /**
         * @brief Get the Entity of this node
         * 
         * @return TEntity* this node's entity
         */
        TEntity *getEntity();

        /**
         * @brief Set wether or not this node is active. Inactive node's draw function will not be executed.
         * Neither will its children.
         * 
         * @param a active status
         */
        void setActive(bool a);

        /**
         * @brief Get wether or not this node is active.
         * 
         * @return true this node is active
         * @return false this node is inactive
         */
        bool getActive();

        /**
         * @brief Move this node under a new parent.
         * @param node new parent, or nullptr to detach this node.
         */
        void setParent(TNode *);

        /**
         * @brief return this node's parent.
         * 
         * @return TNode* parent.
         */
        TNode *getParent();

        /**
         * @brief return the product of the transformations from the root to this node, included.
         * 
         */
        glm::mat4 getWorldMatrix();

        /**
         * @brief return whether this node and all the ones above it are active.
         * 
         */
        bool isVisible();

        /**
         * @brief return the nodes that hang from this one.
         * 
         */
        const std::vector<TNode*> &getChildren();

        /**
         * @brief Set the entity of the public API that starts in this node. It must delete the node before it dies.
         * 
         */
        void setOwner(OBDEntity *);

        /**
         * @brief return the entity of the public API that starts in this node.
         * 
         * @return OBDEntity* nullptr if there is none: the other nodes of the entity do not have it.
         */
        OBDEntity *getOwner();
    private:
        TEntity *entity;
        TNode *parent;
        OBDEntity *owner;
        std::vector<TNode*> children;
        bool active;
};

#endif