#ifndef OBDSOURCEOBJ_H
#define OBDSOURCEOBJ_H

#include "Resource.h"
#include "ResourceManager.h"

struct ResourceMesh {
    std::string name;
    // Buffers. Empty while they are only in the GPU: see ResourceOBJ::getResource
    std::vector<f32> *vbo;
    std::vector<u32> *ibo;
    // Sizes of the buffers, also when they are empty
    u32 numValues;
    u32 numIndices;
    // Buffer ids
	GLuint VAO;
	GLuint VBO;
	GLuint IBO;

    std::string defaultMaterialName;
    // Bounding box
    glm::vec3 aabbMin;
	glm::vec3 aabbMax;
	
	bool isSetup;
};

class ResourceOBJ : public Resource {
    public:
        /**
         * @brief Construct a new Resource O B J object
         * 
         */
        ResourceOBJ();
        /**
         * @brief Destroy the Resource O B J object
         * 
         */
        ~ResourceOBJ();
        /**
         * @brief load the obj file
         * 
         * @param path path to file
         */
        void load(const char *path);
        /**
         * @brief release this resource, freeing up the memory it occupied.
         * 
         */
        void release();

        /**
         * @brief Prepare the mesh to be used later
         * 
         * @param mesh 
         */
		void setupMesh(ResourceMesh *mesh);

        /**
         * @brief Set the ID
         * 
         */
        void setIdentifier(const char *);

        /**
         * @brief returns the id of the resource
         * 
         * @return const char* 
         */
        const char *getIdentifier();

        /**
         * @brief Get the meshes. The engine only keeps their vertices and indices until they are in the GPU: then,
         * this reads the file again. From this call on, they are kept until the resource is freed
         * 
         */
        std::map<std::string, ResourceMesh*> *getResource();

        /**
         * @brief Get the Default Material Path
         * 
         * @return std::string 
         */
        std::string getDefaultMaterialPath();

        /**
         * @brief The same as getResource, but the vertices and the indices can be missing
         * 
         */
        std::map<std::string, ResourceMesh*> *getMeshes();

        /**
         * @brief Free the vertices and the indices that are already in the GPU, unless getResource has given them.
         * They are read again if they are needed
         * 
         */
        void freeGeometry();
    private:
        // To read it again
        std::string file;
        bool geometryGiven;
        void readGeometry();

        std::map<std::string, ResourceMesh*> *meshArray;
        std::string defaultMaterialPath;
};

#endif