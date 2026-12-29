#ifndef OBDSOURCEMANAGER_H
#define OBDSOURCEMANAGER_H

#include "../OBDTypes.h"

#include "Resource.h"

#include <condition_variable>
#include <future>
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
         * @return Resource* 
         */
        Resource *getResource(std::string, bool = false);

        /**
         * @brief Get the resource only if it is already loaded: it never asks for it
         * 
         * @return Resource* nullptr if it is not loaded
         */
        Resource *getLoadedResource(std::string);
    private:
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

		// Protects resources and loading
		std::mutex mutex;
		std::condition_variable loaded;
		// Paths being loaded right now
		std::set<std::string> loading;

        // Resource types
        std::map<std::string, Resource *> resources;
        std::queue<std::string> paths;
        // Currently supported formats.
        std::vector<std::string> supportedFormats;
};

#endif