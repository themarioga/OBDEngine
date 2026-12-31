#include "ResourceManager.h"

#include "ResourceOBJ.h"
#include "ResourceMTL.h"
#include "ResourceJSON.h"
#include "ResourceGLSL.h"
#include "ResourceIMG.h"

#include <chrono>
#include <memory>
#include <sstream>

ResourceManager::ResourceManager() {
	maxThreads = std::thread::hardware_concurrency()-1;
	std::cout << "Info: Tienes acceso a " << maxThreads << " hilos de ejecucion." << std::endl;
    std::string temp[] = {"obj","mtl","json","glsl","bmp","tga","jpg","jpeg","png"};
    supportedFormats.insert(supportedFormats.end(),temp,std::end(temp));
}

ResourceManager::~ResourceManager() {
	// The loads in progress use this object, and the rest are not needed
	{
		std::lock_guard<std::mutex> lock(mutex);
		paths = std::queue<std::string>();
		queued.clear();
	}
	for (std::vector<std::future<void>>::iterator it = tasks.begin(); it != tasks.end(); ++it) {
		it->wait();
	}
	tasks.clear();

	for (std::map<std::string, Resource*>::iterator it = resources.begin(); it != resources.end(); ++it) {
		delete it->second;
	}
	resources.clear();
}

std::string ResourceManager::normalize(const std::string &path) {
	const bool absolute = !path.empty() && path[0] == '/';
	std::vector<std::string> parts;
	std::stringstream stream(path);
	for (std::string part; std::getline(stream, part, '/');) {
		if (part == "" || part == ".") continue;
		if (part != "..") parts.push_back(part);
		else if (!parts.empty() && parts.back() != "..") parts.pop_back();
		else if (!absolute) parts.push_back(part);
	}

	std::string result = absolute ? "/" : "";
	for (size_t i = 0; i < parts.size(); i++) result += (i > 0 ? "/" : "") + parts[i];
	return result;
}

void ResourceManager::Update() {
	// Discard the threads that did not find anything else to load
	for (std::vector<std::future<void>>::iterator it = tasks.begin(); it != tasks.end();) {
		if (it->wait_for(std::chrono::seconds(0)) == std::future_status::ready) it = tasks.erase(it);
		else ++it;
	}

	size_t pending;
	std::exception_ptr error;
	{
		std::lock_guard<std::mutex> lock(mutex);
		pending = paths.size();
		if (!errors.empty()) {
			error = errors.front();
			errors.pop();
		}
	}
	for (; pending > 0 && (i32) tasks.size() < maxThreads; pending--) {
		tasks.push_back(std::async(std::launch::async, [this](){ loadQueued(); }));
	}
	if (error) std::rethrow_exception(error);
}

void ResourceManager::loadQueued() {
	while (true) {
		std::string path;
		{
			std::lock_guard<std::mutex> lock(mutex);
			if (paths.empty()) return;
			path = paths.front();
			paths.pop();
			queued.erase(path);
		}
		try {
			load(path);
		} catch (...) {
			// Update throws it in the main thread
			std::lock_guard<std::mutex> lock(mutex);
			errors.push(std::current_exception());
		}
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
        throw OBDError("extension no soportada (" + extension + ") en el archivo '" + path + "'");
    }
	r -> load(path.c_str());
	return r.release();
}

void ResourceManager::push(std::string path) {
	// Threads available, push a new one to load  resource asynchronously
	if (maxThreads > 0){
		std::lock_guard<std::mutex> lock(mutex);
		// Once is enough
		if (resources.count(path) || loading.count(path) || !queued.insert(path).second) return;
		paths.push(path);
	} else {
		load(path);
	}
}

void ResourceManager::loadResource(std::string path, bool sync) {
	path = normalize(path);
	if (path.find(".") != std::string::npos) {
		if (sync) {
			load(path);
		} else {
			push(path);
		}
	} else {
        throw OBDError("no se puede leer el archivo " + path);
	}
}

Resource *ResourceManager::getResource(std::string path, bool sync) {
	if (path.find(".") != std::string::npos) {
		Resource *r = getLoadedResource(path);
		if (r != nullptr) return r;
		loadResource(path, sync);
		if (sync) return getLoadedResource(path);
		else return nullptr;
	} else {
        throw OBDError("no se puede leer el archivo " + path);
	}
}

Resource *ResourceManager::getLoadedResource(std::string path) {
	path = normalize(path);
	std::lock_guard<std::mutex> lock(mutex);
	std::map<std::string, Resource*>::iterator it = resources.find(path);
	return it != resources.end() ? it -> second : nullptr;
}

std::shared_ptr<void> ResourceManager::reserve(std::string path) {
	path = normalize(path);
	std::lock_guard<std::mutex> lock(mutex);
	std::weak_ptr<void> &r = reserved[path];
	std::shared_ptr<void> user = r.lock();
	if (!user) r = user = std::make_shared<bool>();
	return user;
}

bool ResourceManager::isUsed(const std::string &path, Resource *r) {
	std::map<std::string, std::weak_ptr<void>>::iterator it = reserved.find(path);
	return r->isUsed() || (it != reserved.end() && !it->second.expired());
}

bool ResourceManager::releaseResource(std::string path) {
	path = normalize(path);
	std::unique_ptr<Resource> released;
	{
		std::lock_guard<std::mutex> lock(mutex);
		std::map<std::string, Resource*>::iterator it = resources.find(path);
		if (it == resources.end() || isUsed(path, it->second)) return false;
		released.reset(it->second);
		resources.erase(it);
	}

	// If it was also waiting to be loaded in another thread, it would be loaded again
	std::lock_guard<std::mutex> lock(mutex);
	if (queued.erase(path) == 0) return true;
	std::queue<std::string> others;
	for (; !paths.empty(); paths.pop()) {
		if (paths.front() != path) others.push(paths.front());
	}
	paths.swap(others);
	return true;
}

i32 ResourceManager::releaseUnusedResources() {
	std::vector<std::string> unused;
	{
		std::lock_guard<std::mutex> lock(mutex);
		for (std::map<std::string, std::weak_ptr<void>>::iterator it = reserved.begin(); it != reserved.end();) {
			if (it->second.expired()) it = reserved.erase(it);
			else ++it;
		}
		for (std::map<std::string, Resource*>::iterator it = resources.begin(); it != resources.end(); ++it) {
			if (!isUsed(it->first, it->second)) unused.push_back(it->first);
		}
	}
	for (std::vector<std::string>::iterator it = unused.begin(); it != unused.end(); ++it) releaseResource(*it);
	return unused.size();
}