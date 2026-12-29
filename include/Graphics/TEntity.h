#ifndef TENTITY_H
#define TENTITY_H

#include "../OBDTypes.h"
#include "../OBDEnums.h"
#include "TCache.h"

#include <cmath>

class TEntity {
    public:
        // Entities are deleted through TEntity pointers. Those with OpenGL resources need a live context.
        virtual ~TEntity() {}

        //Implement after inheritance.
        virtual void beginDraw() = 0;
        virtual void endDraw() = 0;

        // Only for the ones given to TCache::queueTransparent: draw what is deeper than from, up to to. The ones
        // that cannot be divided draw everything
        virtual void drawTransparent(f32 from, f32 to) {}
        // Only for the ones that can be divided: depth of the farthest part after this one, or infinity
        virtual f32 nextDepth(f32 after) { return INFINITY; }
        // Reference the matrix cache
        static TCache cache;
};

#endif