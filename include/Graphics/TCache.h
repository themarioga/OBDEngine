#ifndef TCACHE_H
#define TCACHE_H

#include "../OBDTypes.h"
#include "../OBDEnums.h"

class TMesh;
class TEntity;

class TCache {
    public:
        /**
         * @brief Construct a new TCache object
         * 
         */
        TCache();

        /**
         * @brief Destroy the TCache object
         * 
         */
        ~TCache();

        /**
         * @brief 
         * 
         * @param a 
         * @return std::vector<GLuint> 
         */
        std::vector<GLuint> generateAllIDs(GLuint);

        /**
         * @brief Forget a program. The last one deletes the buffers shared by all of them: lights and
         * instances. Must be called once per call to generateAllIDs.
         */
        void releaseProgram(GLuint);

        /**
         * @brief Set the All I Ds object
         * 
         * @param a 
         */
        void setAllIDs(std::vector<GLuint>);

        /**
         * @brief 
         * 
         * @param a 
         * @param b 
         */
        void setID(OBDEnums::OpenGLIDs, GLuint);

        /**
         * @brief 
         * 
         * @param a 
         * @return GLuint 
         */
        GLuint getID(OBDEnums::OpenGLIDs);

        /**
         * @brief Set the View Matrix object
         * 
         * @param a 
         */
        void setViewMatrix(glm::mat4);

        /**
         * @brief Get the View Matrix object
         * 
         * @return glm::mat4 
         */
        glm::mat4 *getViewMatrix();

        /**
         * @brief Set the Projection Matrix object
         * 
         * @param a 
         */
        void setProjectionMatrix(glm::mat4);

        /**
         * @brief Get the Projection Matrix object
         * 
         * @return glm::mat4 
         */
        glm::mat4 *getProjectionMatrix();

        /**
         * @brief Get the product projection * view, updated by the setters of both matrices
         * 
         * @return const glm::mat4& 
         */
        const glm::mat4 &getViewProjectionMatrix();

        /**
         * @brief Set the Camera Position
         * 
         * @param a 
         */
        void setCameraPosition(glm::vec3);

        /**
         * @brief Get the Camera Position
         * 
         * @return glm::vec3 
         */
        glm::vec3 getCameraPosition();

		/**
		 * @brief Get the Lights Buffer object
		 * 
		 * @return GLuint 
		 */
		GLuint getLightsBuffer();

        /**
         * @brief Get the Lights object
         * 
         * @return std::vector<glslLight>* 
         */
        std::vector<glslLight> *getLights();

        /**
         * @brief Add a light to the current frame. It is not sent to the GPU until uploadLights.
         * 
         */
        void addLight(const glslLight &, const glm::vec4 &spot = glm::vec4(0));

        /**
         * @brief Send the lights to the current program, if any was added since the last call.
         * Must be called before drawing with them and before changing the program.
         * 
         */
        void uploadLights();

        /**
         * @brief Enable or disable skipping the meshes that are out of the view.
         * 
         */
        void setFrustumCulling(bool);

        /**
         * @brief Whether the meshes out of the view are skipped.
         * 
         */
        bool getFrustumCulling();

        /**
         * @brief The nodes drawn from now on, until leaveShader, use another program, or the current one
         * if it is 0. Can be nested.
         * 
         */
        void enterShader(GLuint);

        /**
         * @brief End of the nodes that use another program. Goes back to the previous one.
         * 
         */
        void leaveShader();

        /**
         * @brief For the entities that have their own program: while this exists, it is the current one. It does nothing
         * if it already was, or if it is 0. The meshes that wait have to be flushed before
         * 
         */
        class OwnProgram {
            public:
                OwnProgram(TCache &, GLuint programID);
                ~OwnProgram();
                OwnProgram(const OwnProgram &) = delete;
                OwnProgram &operator=(const OwnProgram &) = delete;
            private:
                TCache &cache;
                bool changed;
        };

        /**
         * @brief Whether a mesh can be skipped now. Never with another program, as it may move the vertices.
         * 
         */
        bool canCull();

        /**
         * @brief Enable or disable grouping the meshes by material.
         * 
         */
        void setMeshSorting(bool);

        /**
         * @brief Whether the meshes are grouped by material.
         * 
         */
        bool getMeshSorting();

        /**
         * @brief From now on, and until endFrame, meshes can wait in the queue.
         * 
         */
        void beginFrame();

        /**
         * @brief Draw the meshes that are still waiting and forget the lights.
         * 
         */
        void endFrame();

        /**
         * @brief Whether a mesh can wait in the queue now, instead of being drawn when it is visited.
         * 
         */
        bool canQueue();

        /**
         * @brief Leave a mesh waiting until flushMeshes.
         * 
         */
        void queueMesh(TMesh*);

        /**
         * @brief Draw the opaque meshes that are waiting, grouped by material. Must be called before changing
         * the program and before drawing anything else.
         * 
         */
        void flushMeshes();

        /**
         * @brief Draw everything that is waiting: the opaque meshes, and the transparent entities from back to front.
         * Must be called before anything that changes how they look (camera, lights) and before drawing anything
         * that has to be over them.
         * 
         */
        void flushAll();

        /**
         * @brief Whether a transparent entity can wait now, instead of being drawn when it is visited. Also with
         * another program, that is remembered.
         * 
         */
        bool canQueueTransparent();

        /**
         * @brief Leave a transparent entity waiting until flushAll, that calls its drawTransparent with the current
         * program.
         * 
         * @param depth See getDepth
         * @param divisible Whether other entities can be drawn among its parts. See TEntity::nextDepth
         */
        void queueTransparent(TEntity *, f32 depth, bool divisible = false);

        /**
         * @brief The same for a mesh
         * 
         */
        void queueTransparent(TMesh *);

        /**
         * @brief Position of a point of the world along the view axis: the lowest is the farthest.
         * 
         */
        f32 getDepth(glm::vec3);

        /**
         * @brief Set how many copies of a mesh are needed to draw them with a single call.
         * 
         */
        void setMinInstances(i32);

        /**
         * @brief Get the Matrix Stack object
         * 
         * @return std::stack<glm::mat4>& 
         */
        std::stack<glm::mat4>& getMatrixStack();

		/**
		 * @brief Set the Screen Size object
		 * 
		 */
		void setScreenSize(glm::vec2);

		/**
		 * @brief Get the Screen Size object
		 * 
		 * @return glm::vec2 
		 */
		glm::vec2 getScreenSize();
    private:
        /**
         * @brief Tell the current program how many lights there are in the buffer.
         * 
         */
        void sendLightAmount();
        
        std::stack<glm::mat4> matrixStack;

        std::vector<GLuint> parameterIDs;

        glm::mat4 viewMatrix;
        glm::mat4 projectionMatrix;
        glm::mat4 viewProjectionMatrix;
		glm::vec3 cameraPosition;

		glm::vec2 screenSize;

		GLuint lightsID;
		i32 lightsUsers;
		bool lightsPending;

		bool frustumCulling;

		// Locations of every program, and of the ones left by enterShader
		std::map<GLuint, std::vector<GLuint>> programs;
		std::vector<std::vector<GLuint>> outerIDs;

		struct QueuedMesh {
			uint64_t key;
			u32 order;
			TMesh *mesh;
		};
		std::vector<QueuedMesh> meshQueue;
		// In the order in which they are drawn, with the current program
		std::vector<TMesh*> meshRun;
		void drawMeshRun();

		struct Transparent {
			f32 depth;
			TEntity *entity;
			TMesh *mesh; // Null if it is another entity
			size_t program; // In transparentPrograms
			bool divisible;
		};
		std::vector<Transparent> transparents;
		// Locations of the programs that they use
		std::vector<std::vector<GLuint>> transparentPrograms;
		void addTransparent(Transparent);
		void flushTransparents();
		// Change to a program whose lights are already up to date
		void useLocations(const std::vector<GLuint> &);
		bool meshSorting;
		bool drawingFrame;

		// Copies of a mesh in the queue. The vectors are kept to reuse their memory
		struct MeshGroup {
			size_t first, count;
			size_t instance; // Position of its first matrix in instances
		};
		std::vector<MeshGroup> meshGroups;
		std::vector<glm::mat4> instances;
		GLuint instancesID;
		i32 minInstances;
        std::vector<glslLight> *lights;
        // Direction of each spot and cosine of its angle. In the buffer they go after all the lights, so the
        // shaders that do not know them still work
        std::vector<glm::vec4> spots;
        // How many lights fit in the block of each program: applications may have old copies of the shader
        std::map<GLuint, i32> lightCapacities;
        i32 lightCapacity();
        // The most lights that did not fit in this frame, and in any other that was warned
        i32 ignoredLights, warnedLights, ignoredCapacity;
};

#endif