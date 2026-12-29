#ifndef TPARTICLESYSTEM_H
#define TPARTICLESYSTEM_H

#include "TEntity.h"
#include "TParticle.h"

class TParticleSystem : public TEntity {
    
    public:
        /**
         * @brief TParticleSystem constructor.
         * 
         */
        TParticleSystem();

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
        std::vector<std::pair<f32, TParticle*>> sorted;

        GLuint VAO;
        GLuint VBO;

        // Program that the location belongs to
        GLuint program;
        GLint viewProjectionID;
};

#endif