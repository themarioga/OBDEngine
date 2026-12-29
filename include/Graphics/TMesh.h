#ifndef TMESH_H
#define TMESH_H

#include "TEntity.h"

#include "../OBDMaterial.h"

class TMesh : public TEntity {
    public:
        /**
         * @brief 
         * 
         */
        TMesh(glslMesh*, OBDMaterial*);

        /**
         * @brief 
         * 
         */
        ~TMesh();

        /**
         * @brief 
         * 
         */
        void beginDraw();

        /**
         * @brief 
         * 
         */
        void endDraw();

        /**
         * @brief Set the Material object
         * 
         * @param m 
         */
        void setMaterial(OBDMaterial *m);

        /**
         * @brief Set the Material object
         * 
         * @param m 
         */
        OBDMaterial *getMaterial();

        /**
         * @brief Allow skipping the mesh when it is out of the view. Disable it if the shader moves
         * the vertices out of the box of the model. Enabled by default.
         * 
         */
        void setCullable(bool);

        /**
         * @brief Whether the mesh can be skipped when it is out of the view.
         * 
         */
        bool getCullable();

        /**
         * @brief Draw the mesh with the matrices of its last visit.
         * 
         * @param previous mesh drawn just before, whose state can be reused, or nullptr
         */
        void draw(const TMesh *previous);

        /**
         * @brief Draw several copies of the mesh with one call. The buffer with their model matrices has
         * to be bound to GL_ARRAY_BUFFER, and the program needs the attribute instanceModel.
         * 
         * @param previous mesh drawn just before, whose state can be reused, or nullptr
         * @param count number of copies
         * @param first position in the buffer of the first matrix
         */
        void drawInstances(const TMesh *previous, size_t count, size_t first);

        /**
         * @brief Whether the other mesh only differs in its matrix.
         * 
         */
        bool isCopy(const TMesh&) const;

        /**
         * @brief Model matrix of the last visit.
         * 
         */
        const glm::mat4 &getModelMatrix() const;

        /**
         * @brief Meshes with similar keys share state. The transparent ones have the highest key.
         * 
         */
        uint64_t getSortKey() const;

        /**
         * @brief Position of its center along the view axis in the last visit, if it is transparent: the lowest is the
         * farthest. 0 for the opaque ones, that do not need an order
         * 
         */
        f32 getDepth() const;
    private:
        enum { DIFFUSE, OCLUSIONS, SPECULAR, ALPHA, TEXTURES };

        void bindState(const TMesh *previous);
        void sendCamera();
        void bindMaterial();

        /**
         * @brief Copy the current values of the material and take note of what has to be uploaded.
         * 
         */
        void refreshMaterial();
        void refreshSortKey();
        bool sameMaterial(const TMesh&) const;

        glslMesh *mesh;
        OBDMaterial *material;

        // Of the last visit
        glm::mat4 modelMatrix;
        glm::mat4 MV;
        glm::mat4 MVP;

        bool cullable;
        
        GLuint materialID;
        GLuint textureID;

        // Material of the last visit, and whether the buffers do not have it yet
        glslMaterial values;
        glslTexture textures;
        GLuint textureIDs[TEXTURES];
        bool materialPending;
        bool texturesPending;
        uint64_t sortKey;
};

#endif
