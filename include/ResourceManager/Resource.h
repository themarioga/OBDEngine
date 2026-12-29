#ifndef OBDSOURCE_H
#define OBDSOURCE_H

#include "../OBDTypes.h"
#include "../OBDEnums.h"

#include <memory>

class Resource {
    public:
        // Resources are deleted through Resource pointers by the ResourceManager
        virtual ~Resource() {}

        /**
         * @brief Whoever keeps what this returns is using the resource, so ResourceManager does not free it. The
         * objects, animations, textures and images do it
         * 
         */
        std::shared_ptr<void> use() { return users; }

        bool isUsed() { return users.use_count() > 1; }

        virtual void load(const char *path) = 0;
        virtual void release() = 0;

        virtual void setIdentifier(const char *) = 0;
        virtual const char *getIdentifier() = 0;
    protected:
        const char *identifier;
    private:
        // One for the resource itself. It can outlive it
        std::shared_ptr<void> users = std::make_shared<bool>();
};

#endif