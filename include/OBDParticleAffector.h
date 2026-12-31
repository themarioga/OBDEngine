#ifndef OBDPARTICLEAFFECTOR_H
#define OBDPARTICLEAFFECTOR_H

#include "OBDSceneNode.h"

#include "Graphics/TParticle.h"

/**
 * @brief The different types of OBDParticleAffector
 * 
 */
enum ParticleAffectorType {
    Attract,
    FadeOut,
    Gravity,
    Rotate,
    Scale,
    Count
};

class OBDParticleAffector {
    
    public:
        /**
         * @brief OBDParticleAffector constructor.
         * 
         */
        OBDParticleAffector();

        /**
         * @brief OBDParticleAffector destructor.
         * 
         */
        virtual ~OBDParticleAffector();

        /**
         * @brief Change the particles. The system calls it in each update, before moving them. Their positions and
         * velocities (TParticle::setVelocity, per second) are in the world, or in the system if they follow it.
         * 
         * @param now current time, in milliseconds.
         * @param lastCall time of the last call.
         * @param particles
         */
        virtual void affect(i32 now, i32 lastCall, const std::vector<TParticle*> &particles) = 0;
        
        /**
         * @brief Get the OBDParticleAffector is enabled or not.
         * 
         * @return true when is enabled.
         * @return false when is not enabled.
         */
        bool getEnabled();

        /**
         * @brief Set if the OBDParticleAffector is enabled or not.
         * 
         * @param True when it is going to be enabled and false in other case.
         */
        void setEnabled(bool);

    protected:
        // Seconds that a particle has lived since the last call
        static f32 getSeconds(TParticle*, i32 now, i32 lastCall);

    private:
        bool enabled;
        
        //ParticleAffectorType type;
};

/**
 * @brief Accelerates the particles.
 * 
 */
class OBDGravityAffector : public OBDParticleAffector {
    public:
        // In units per second squared
        OBDGravityAffector(glm::vec3 acceleration = glm::vec3(0, -9.8, 0));
        void affect(i32, i32, const std::vector<TParticle*>&);
    private:
        glm::vec3 acceleration;
};

/**
 * @brief Moves the particles towards a point of the world. With a negative speed, away from it.
 * 
 */
class OBDAttractAffector : public OBDParticleAffector {
    public:
        // Speed in units per second
        OBDAttractAffector(glm::vec3 point, f32 speed);
        void affect(i32, i32, const std::vector<TParticle*>&);
    private:
        glm::vec3 point;
        f32 speed;
};

/**
 * @brief Turns the particles around a point of the world.
 * 
 */
class OBDRotateAffector : public OBDParticleAffector {
    public:
        // Speed in degrees per second around each axis
        OBDRotateAffector(glm::vec3 pivot, glm::vec3 speed);
        void affect(i32, i32, const std::vector<TParticle*>&);
    private:
        glm::vec3 pivot;
        glm::vec3 speed;
};

/**
 * @brief Changes the size of the particles little by little, from the initial one to the given one at the end of their life.
 * 
 */
class OBDScaleAffector : public OBDParticleAffector {
    public:
        OBDScaleAffector(glm::vec2 endSize);
        void affect(i32, i32, const std::vector<TParticle*>&);
    private:
        glm::vec2 endSize;
};

/**
 * @brief Changes the color of the particles at the end of their life.
 * 
 */
class OBDFadeOutAffector : public OBDParticleAffector {
    public:
        // Milliseconds that it lasts. They disappear without changing their color
        OBDFadeOutAffector(i32 fadeTime);
        // They change to another color, which should have an alpha of 0 to disappear
        OBDFadeOutAffector(i32 fadeTime, OBDColor endColor);
        void affect(i32, i32, const std::vector<TParticle*>&);
    private:
        i32 fadeTime;
        bool keepColor;
        OBDColor endColor;
};

#endif
