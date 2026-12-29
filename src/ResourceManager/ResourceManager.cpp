#include "ResourceManager.h"

#include "ResourceOBJ.h"
#include "ResourceMTL.h"
#include "ResourceJSON.h"
#include "ResourceGLSL.h"
#include "ResourceIMG.h"

#include <chrono>
#include <memory>

ResourceManager::ResourceManager() {
	maxThreads = std::thread::hardware_concurrency()-1;
	std::cout << "Info: Tienes acceso a " << maxThreads << " hilos de ejecucion." << std::endl;
    std::string temp[] = {"obj","mtl","json","glsl","bmp","tga","jpg","jpeg","png"};
    supportedFormats.insert(supportedFormats.end(),temp,std::end(temp));
}

ResourceManager::~ResourceManager() {
	// The loads in progress use this object
	for (std::vector<std::future<void>>::iterator it = tasks.begin(); it != tasks.end(); ++it) {
		it->wait();
	}
	tasks.clear();

	for (std::map<std::string, Resource*>::iterator it = resources.begin(); it != resources.end(); ++it) {
		delete it->second;
	}
	resources.clear();
}

void ResourceManager::Update() {
	// Discard the finished loads
	for (std::vector<std::future<void>>::iterator it = tasks.begin(); it != tasks.end();) {
		if (it->wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
			std::future<void> task = std::move(*it);
			it = tasks.erase(it);
			task.get();
		} else {
			++it;
		}
	}

	if ((i32) tasks.size() < maxThreads && paths.size()){
		std::string path = paths.front();
		paths.pop();
		tasks.push_back(std::async(std::launch::async, [this, path](){
			load(path);
			//std::cout << "Se ha cargado asincronamente: " << path << std::endl;
		}));
	}
}

void ResourceManager::load(std::string path) {
	{
		std::unique_lock<std::mutex> lock(mutex);
		loaded.wait(lock, [&](){ return loading.find(path) == loading.end(); });
		if (resources.find(path) != resources.end()) return;
		loading.insert(path);
	}

	// Read the file without blocking the other loads
	Resource *r = nullptr;
	try {
		r = createResource(path);
	} catch (...) {
		std::lock_guard<std::mutex> lock(mutex);
		loading.erase(path);
		loaded.notify_all();
		throw;
	}

	std::lock_guard<std::mutex> lock(mutex);
	resources.insert(std::pair<std::string, Resource*>(path, r));
	loading.erase(path);
	loaded.notify_all();
}

Resource *ResourceManager::createResource(std::string path) {
	// Parse the name and get the format
    std::size_t found = path.find_last_of(".");
    std::string extension = path.substr(found+1);
	std::unique_ptr<Resource> r;
	// Make sure the format is supported
    if (extension.find("obj") != std::string::npos) {
        r.reset(new ResourceOBJ());
    } else if (extension.find("mtl") != std::string::npos) {
        r.reset(new ResourceMTL());
    } else if (extension.find("json") != std::string::npos) {
        r.reset(new ResourceJSON());
    } else if (extension.find("glsl") != std::string::npos) {
        r.reset(new ResourceGLSL());
    } else if (extension.find("bmp") != std::string::npos || extension.find("tga") != std::string::npos || extension.find("jpg") != std::string::npos || extension.find("jpeg") != std::string::npos || extension.find("png") != std::string::npos) {
        r.reset(new ResourceIMG());
    } else {
		// Format is not currently supported
        std::cerr << "Error: extension no soportada (" << extension << ") en el archivo '" << path << "'." << std::endl;
        exit(0);
    }
	r -> load(path.c_str());
	return r.release();
}

void ResourceManager::push(std::string path) {
	// Threads available, push a new one to load  resource asynchronously
	if (maxThreads > 0){
		paths.push(path);
	} else {
		load(path);
	}
}

void ResourceManager::loadResource(std::string path, bool sync) {
	if (path.find(".") != std::string::npos) {
		if (sync) {
			load(path);
		} else {
			push(path);
		}
	} else {
        std::cerr << "Error: no se puede leer el archivo " << path << std::endl;
        exit(0);
	}
}

Resource *ResourceManager::getResource(std::string path, bool sync) {
	if (path.find(".") != std::string::npos) {
		Resource *r = getLoadedResource(path);
		if (r != nullptr) return r;
		loadResource(path, sync);
		if (sync) return getResource(path);
		else return nullptr;
	} else {
        std::cerr << "Error: no se puede leer el archivo " << path << std::endl;
        exit(0);
	}
}

Resource *ResourceManager::getLoadedResource(std::string path) {
	std::lock_guard<std::mutex> lock(mutex);
	std::map<std::string, Resource*>::iterator it = resources.find(path);
	return it != resources.end() ? it -> second : nullptr;
}

//ToDo: release resource