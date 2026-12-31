#ifndef TPARTICLESYSTEM_H
#define TPARTICLESYSTEM_H

#include "TEntity.h"
#include "TParticle.h"

class TParticleSystem : public TEntity {
    
    public:
        /**
         * @brief TParticleSystem constructor.
         * 
         * @param programID 0 to use the one of the node
         */
        TParticleSystem(GLuint programID = 0);

        /**
         * @brief TParticleSystem destructor.
         * 
         */
        virtual ~TParticleSystem();

        /**
         * @brief Draw the particles.
         * 
         */
        void beginDraw();

        /**
         * @brief End the draw the particles.
         * 
         */
        void endDraw();

        /**
         * @brief Set the particles of the system particle.
         * 
         */
        void setParticles(std::vector<TParticle*>);

        /**
         * @brief Get the particles of the system particle.
         * 
         * @return the list itself: whoever takes a particle out of it has to delete it.
         */
        std::vector<TParticle*> &getParticles();

        /**
         * @brief Whether the positions of the particles are in the node instead of in the world
         * 
         */
        void setLocal(bool);

        void drawTransparent(f32 from, f32 to);

        f32 nextDepth(f32 after);

    private:
        //Particles of the particle system.
        std::vector<TParticle*> particles;

        // Two triangles for each particle, rebuilt in each frame
        struct Vertex {
            glm::vec3 position;
            glm::vec4 color;
            glm::vec2 uv;
        };
        std::vector<Vertex> vertices;
        // With their depth, from back to front
        std::vector<std::pair<f32, TParticle*>> sorted;
        size_t firstAfter(f32 depth);

        bool local;

        GLuint VAO;
        GLuint VBO;

        // The one given, and the one that the location belongs to
        GLuint ownProgram;
        GLuint program;
        GLint viewProjectionID;
};

#endif