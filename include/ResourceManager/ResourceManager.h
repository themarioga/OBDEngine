#ifndef OBDSOURCEMANAGER_H
#define OBDSOURCEMANAGER_H

#include "../OBDTypes.h"

#include "Resource.h"

#include <condition_variable>
#include <exception>
#include <future>
#include <memory>
#include <mutex>
#include <set>

class ResourceManager {
    public:
        /**
         * @brief Construct a new Resource Manager object
         * 
         */
        ResourceManager();
        /**
         * @brief Destroy the Resource Manager object and every resource it has loaded, waiting for
         * the asynchronous loads in progress. It needs a live OpenGL context.
         * 
         */
        ~ResourceManager();

		/**
		 * @brief manage the threads currently alive
		 * 
		 */
		void Update();

        /**
         * @brief load a resource asynchronously
         * 
         */
        void loadResource(std::string, bool = true);

        /**
         * @brief Get the Resource object
         * 
         * @param sync true: wait until it is loaded. false: if it is not, load it in the background and return
         * nullptr, so it has to be asked for again later
         * @return Resource* 
         */
        Resource *getResource(std::string, bool sync);

        /**
         * @brief Get the resource only if it is already loaded: it never asks for it
         * 
         * @return Resource* nullptr if it is not loaded
         */
        Resource *getLoadedResource(std::string);

        /**
         * @brief Free a resource, with its memory in the GPU. The pointers to it stop being valid. If it is needed
         * later, it is read again. Call it from the thread that draws
         * 
         * @return false if it is not loaded, or if something still uses it: the objects, animations, textures (of any
         * material that has not been deleted) and images that were created with it
         */
        bool releaseResource(std::string);

        /**
         * @brief Free every resource that nothing uses, for example after deleting the objects of a level. The ones
         * that were loaded in advance are also freed, unless Resource::use is kept
         * 
         * @return how many
         */
        i32 releaseUnusedResources();

        /**
         * @brief While what this returns is kept, the resource of this path is not freed, even if it is not loaded yet
         * 
         */
        std::shared_ptr<void> reserve(std::string);

        /**
         * @brief Every function here does this to the paths, so the different ways to write one are the same resource:
         * remove "." and repeated "/", and each ".." with the folder before it. It does not look at the disk, so
         * if that folder is a symbolic link the result is another file
         * 
         */
        static std::string normalize(const std::string &path);
    private:
        // With the mutex locked
        bool isUsed(const std::string &path, Resource *);

        /**
         * @brief load the resource indicated with the path only if 
         * its format is supported. If another thread is already loading it, wait for it.
         * 
         */
        void load(std::string);

        /**
         * @brief create and load the resource that matches the path's extension
         *
         * @return Resource*
         */
        Resource *createResource(std::string);

        /**
         * @brief pushes a thread to load a resource asynchronously only if the are 
         * available threads
         * 
         */
        void push(std::string);

        // Asynchronous loading
		i32 maxThreads;
		std::vector<std::future<void>> tasks;
		// What each thread does until there is nothing else in paths
		void loadQueued();

		// Protects what the threads use: resources, loading, reserved, paths, queued and errors
		std::mutex mutex;
		std::condition_variable loaded;
		// Paths being loaded right now
		std::set<std::string> loading;
		std::map<std::string, std::weak_ptr<void>> reserved;

        // Resource types
        std::map<std::string, Resource *> resources;
        std::queue<std::string> paths;
        std::set<std::string> queued;
        // Of the loads in other threads, until Update throws them
        std::queue<std::exception_ptr> errors;
        // Currently supported formats.
        std::vector<std::string> supportedFormats;
};

#endif