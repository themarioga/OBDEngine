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
         * @brief Meshes with similar keys share state. The transparent ones have the highest key.
         * 
         */
        uint64_t getSortKey() const;
    private:
        enum { DIFFUSE, OCLUSIONS, SPECULAR, ALPHA, TEXTURES };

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
