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
    private:
        /**
         * @brief Update the material buffers if the material changed since the last upload.
         * 
         */
        void uploadMaterial();

        glslMesh *mesh;
        OBDMaterial *material;

		glm::mat4 modelMatrix;

        bool cullable;
        
        GLuint materialID;
        GLuint textureID;

        // Contents of the buffers
        glslMaterial uploadedMaterial;
        glslTexture uploadedTextures;
};

#endif