#ifndef OBDSOURCE_H
#define OBDSOURCE_H

#include "../OBDTypes.h"
#include "../OBDEnums.h"

#include <memory>
#include <string>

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

        /**
         * @brief The path it was loaded from, unless it is changed. What getIdentifier returns is valid until then
         * 
         */
        void setIdentifier(const char *i) { identifier = i; }
        const char *getIdentifier() { return identifier.c_str(); }
    private:
        std::string identifier;
        // One for the resource itself. It can outlive it
        std::shared_ptr<void> users = std::make_shared<bool>();
};

#endif