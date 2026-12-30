#ifndef OBDPARTICLEEMITER_H
#define OBDPARTICLEEMITER_H

#include "Graphics/TParticle.h"

#include <random>

/**
 * @brief The different types of OBDParticleEmiter.
 * 
 */
enum ParticleEmiterType {
    Point
};

class OBDParticleEmiter {
    
    public:
        /**
         * @brief OBDParticleEmiter constructor.
         * 
         */
        OBDParticleEmiter();

        /**
         * @brief OBDParticleEmiter destructor.
         * 
         */
        ~OBDParticleEmiter();

        /**
         * @brief Create the particles of the time since the last call, around the origin. The system places them.
         * 
         * @param now current time, in milliseconds.
         * @param lastCall time of the last call.
         * @param particles list where they are added.
         */
        void emit(i32 now, i32 lastCall, std::vector<TParticle*> &particles);

        /**
         * @brief Get the type of OBDParticleEmiter.
         * 
         * @return ParticleEmiterType that will be the value of type variable.
         */
        ParticleEmiterType getType();

        /**
         * @brief Get the velocity of the particles when they are born.
         * 
         * @return glm::vec3 in units per second.
         */
        glm::vec3 getVelocity();

        /**
         * @brief The same as getVelocity, but in units per millisecond.
         * 
         */
        __attribute__((deprecated("use getVelocity, in units per second"))) glm::vec3 getDirection();

        /**
         * @brief Get the maximum start size of OBDParticleEmiter.
         * 
         * @return glm::vec2 that will be the value of the maxStartSize variable.
         */
        glm::vec2 getMaxStartSize();

        /**
         * @brief Get the minimum start size of OBDParticleEmiter.
         * 
         * @return glm::vec2 that will be the value of the minStartSize variable.
         */
        glm::vec2 getMinStartSize();

        /**
         * @brief Get the maximum angle of OBDParticleEmiter.
         * 
         * @return i32 that will be the value of the maxAngle variable.
         */
        i32 getMaxAngle();

        /**
         * @brief Get the maximum life time of OBDParticleEmiter.
         * 
         * @return i32 that will be the value of the maxLifeTime variable.
         */
        i32 getMaxLifeTime();

        /**
         * @brief Get the minimum life time of OBDParticleEmiter.
         * 
         * @return i32 that will be the value of the minLifeTime variable.
         */
        i32 getMinLifeTime();
        
        /**
         * @brief Get the maximum number of particles per second of OBDParticleEmiter.
         * 
         * @return i32 that will be the value of the maxParticlesPerSecond.
         */
        i32 getMaxParticlesPerSecond();

        /**
         * @brief Get the minimum number of particles per second of OBDParticleEmiter.
         * 
         * @return i32 that will be the value of the minParticlesPerSecond.
         */
        i32 getMinParticlesPerSecond();

        /**
         * @brief Get the maximum value of start color of OBDParticleEmiter.
         * 
         * @return OBDColor that will be the value of the maxStartColor variable.
         */
        OBDColor* getMaxStartColor();

        /**
         * @brief Get the minimum value of start color of OBDParticleEmiter.
         * 
         * @return OBDColor that will be the value of minStartColor variable.
         */
        OBDColor* getMinStartColor();

        /**
         * @brief Set the velocity of the particles when they are born, in units per second, as in the affectors. Inside
         * the engine, TParticle keeps it in units per millisecond.
         * 
         */
        void setVelocity(glm::vec3);

        /**
         * @brief The same as setVelocity, but in units per millisecond.
         * 
         */
        __attribute__((deprecated("use setVelocity, in units per second"))) void setDirection(glm::vec3);

        /**
         * @brief Set the value of the maxStartSize variable.
         * 
         */
        void setMaxStartSize(glm::vec2);

        /**
         * @brief Set the value of the minStartSize variable.
         * 
         */
        void setMinStartSize(glm::vec2);

        /**
         * @brief Set the value of the maxAngle variable.
         * 
         */
        void setMaxAngle(i32);

        /**
         * @brief Set the value of the maxLifeTime variable.
         * 
         */
        void setMaxLifeTime(i32);

        /**
         * @brief Set the value of the minLifeTime variable.
         * 
         */
        void setMinLifeTime(i32);

        /**
         * @brief Set the value of the maxParticlesPerSecond variable.
         * 
         */
        void setMaxParticlesPerSecond(i32);

        /**
         * @brief Set the value of the minParticlesPerSecond variable.
         * 
         */
        void setMinParticlesPerSecond(i32);

        /**
         * @brief Set the value of maxStartColor variable.
         * 
         */
        void setMaxStartColor(OBDColor*);

        /**
         * @brief Set the minStartColor variable.
         * 
         */
        void setMinStartColor(OBDColor*);

        /**
         * @brief Set if the OBDParticleEmiter is going to be active or not.
         * 
         * @param True when it is going to be activa and false in other case.
         */
        void setActive(bool);

    protected:

        //Type of the OBDParticleEmiter.
        ParticleEmiterType type;

        //Velocity of the particles when they are born, in units per second.
        glm::vec3 velocity;

        //Maximum start size of the OBDParticleEmiter.
        glm::vec2 maxStartSize;

        //Minimum start size of the OBDParticleEmiter.
        glm::vec2 minStartSize;

        //Max angle with which the particles are going to be emited.
        i32 maxAngle;

        //Maximum life time of the particles.
        i32 maxLifeTime;

        //Minimum life time of the particles.
        i32 minLifeTime;

        //Maximum number of particles per second.
        i32 maxParticlesPerSecond;

        //Minimum number of particles per second.
        i32 minParticlesPerSecond;

        //Maximum start color of the particles.
        OBDColor* maxStartColor;

        //Minimum start color of the particles.
        OBDColor* minStartColor;

        //True when the OBDParticleEmiter is active and false in other case.
        bool active;

        //Part of the next particle that is already due.
        f32 pending;

        std::mt19937 generator;

        //Between both values.
        f32 random(f32, f32);
};

#endif