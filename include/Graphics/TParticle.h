#ifndef TPARTICLE_H
#define TPARTICLE_H

#include "../OBDColor.h"

class TParticle {
    
    public:
        // Color, start color, end and start time in milliseconds, position, start direction and direction in units per
        // MILLISECOND (see setVelocity), size and start size
        TParticle(OBDColor, OBDColor, i32, i32, glm::vec3, glm::vec3, glm::vec3, glm::vec2, glm::vec2);

        virtual ~TParticle();
        
        void setColor(OBDColor);
        void setStartColor(OBDColor);
        void setEndTime(i32);
        void setStartTime(i32);
        void setPosition(glm::vec3);
        // Velocities in units per second
        void setStartVelocity(glm::vec3);
        void setVelocity(glm::vec3);
        // The same in units per millisecond
        __attribute__((deprecated("use setStartVelocity, in units per second"))) void setStartDirection(glm::vec3);
        __attribute__((deprecated("use setVelocity, in units per second"))) void setDirection(glm::vec3);
        void setSize(glm::vec2);
        void setStartSize(glm::vec2);

        OBDColor getColor();
        OBDColor getStartColor();
        i32 getEndTime();
        i32 getStartTime();
        glm::vec3 getPosition();
        glm::vec3 getStartVelocity();
        glm::vec3 getVelocity();
        __attribute__((deprecated("use getStartVelocity, in units per second"))) glm::vec3 getStartDirection();
        __attribute__((deprecated("use getVelocity, in units per second"))) glm::vec3 getDirection();
        glm::vec2 getSize();
        glm::vec2 getStartSize();

    private:
        OBDColor color;
        OBDColor startColor;

        i32 endTime;
        i32 startTime;
    
        glm::vec3 position;
        // Units per millisecond
        glm::vec3 startDirection;
        glm::vec3 direction;
        glm::vec2 size;
        glm::vec2 startSize;
};

#endif