#ifndef OBDPARTICLESYSTEM_H
#define OBDPARTICLESYSTEM_H

#include "OBDSceneNode.h"
#include "OBDShaderProgram.h"
#include "OBDParticleEmiter.h"
#include "OBDParticleAffector.h"

class OBDParticleSystem : public OBDEntity {
    
    public:
        /**
         * @brief OBDParticleSystem constructor.
         * 
         * @param OBDSceneNode will be layer where the OBDParticleSystem is going to be created.
         * @param glm::vec3 will be the position where the OBDParticleSystem is going to be created.
         */
        OBDParticleSystem(OBDSceneNode*, glm::vec3);

        /**
         * @brief The same, with the program that draws the particles. Without it, they use the one of the node.
         * 
         */
        OBDParticleSystem(OBDSceneNode*, OBDShaderProgram*, glm::vec3);

        /**
         * @brief OBDParticleSystem destructor.
         * 
         */
        ~OBDParticleSystem();

        /**
         * @brief Delete all the affectors in the OBDParticleSystem.
         * 
         */
        void clearAffectors();

        /**
         * @brief Set the emiter that is going to use the OBDParticleSystem.
         * 
         * @param OBDParticleEmiter will be the new emiter of the OBDParticleSystem.
         */
        void setEmiter(OBDParticleEmiter*);
        
        /**
         * @brief Add an affector to the OBDParticleSystem.
         * 
         * @param OBDParticleAffector will be the new affector of the OBDParticleSystem.
         */
        void addAffector(OBDParticleAffector*);
       
        /**
         * @brief Create, move and remove the particles. Call it in each frame: without it nothing changes.
         * 
         * The particles are born where the system is, and then they do not follow it: see setFollow.
         * 
         * @param milliseconds since the last call.
         */
        void update(f32 milliseconds);

        /**
         * @brief Set whether the particles that are already born follow the system when it, or something above it,
         * moves, turns or is scaled: for example, for an aura. Initially they do not. Their size does not change.
         * 
         * The affectors use then the coordinates of the system: (0, 0, 0) is its position. The particles that are
         * alive stay where they are, unless the scale is 0.
         * 
         */
        void setFollow(bool);

        bool getFollow();

        /**
         * @brief Get the number of particles that are alive.
         * 
         * @return u32 
         */
        u32 getParticleAmount();

        /**
         * @brief Create a emitter of point type.
         * 
         * @param velocity will be the velocity of the particles when they are born, in units per second.
         * @param particlesPerSecond will be the number of particles per second of the emiter.
         * @param StartColor will be the start color of the particles.
         * @param lifeTime will be the life time of the particles, in milliseconds.
         * @param maxAngleDegrees will be the maximum angles with which the emiter is going to emit the particles.
         * @param startSize will be the start size of the particles.
         */
        void createEmiter(glm::vec3 velocity = glm::vec3(0.0f, 30.0f, 0.0f), i32 particlesPerSecond = 5, OBDColor StartColor = OBDColor(1, 0, 0, 1), i32 lifeTime = 2000, i32 maxAngleDegrees = 0, glm::vec2 startSize = glm::vec2(5.0f, 5.0f));

        /**
         * @brief The same as createEmiter, but the direction is in units per millisecond.
         * 
         */
        __attribute__((deprecated("use createEmiter, with the velocity in units per second"))) void createPointEmitter(glm::vec3 direction = glm::vec3(0.0f, 0.03f, 0.0f), i32 particlesPerSecond = 5, OBDColor StartColor = OBDColor(1, 0, 0, 1), i32 lifeTime = 2000, i32 maxAngleDegrees = 0, glm::vec2 startSize = glm::vec2(5.0f, 5.0f));

    private:
        //Pointer to the node of the particle system.
        TNode* particleSystemNode;

        //Emiter that is going to use the OBDParticleSystem.
        OBDParticleEmiter* emiter;

        //Affectors that are going to affect to the emiter of the OBDParticleSystem.
        std::vector<OBDParticleAffector*> affectors;

        bool follow;

        //Milliseconds since the creation of the OBDParticleSystem, and the ones of the last update.
        double time;
        i32 lastUpdate;
};

#endif