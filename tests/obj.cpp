// Prints a summary of what the OBJ loader reads, to be compared with reference/obj.txt
#include <cstdint>

#include <objloader/OBJ_Loader.h>
#include "grid.h"

static uint64_t hash(const void *data, size_t size, uint64_t h) {
	for (size_t i = 0; i < size; i++) h = (h ^ ((const unsigned char*) data)[i]) * 1099511628211ull;
	return h;
}

static void summary(const char *title, const char *path) {
	objl::Loader loader;
	if (!loader.LoadFile(path)) {
		printf("%s: could not be loaded\n", title);
		exit(1);
	}
	for (auto &m : loader.LoadedMeshes) {
		uint64_t v = 14695981039346656037ull, i = v;
		for (auto &x : m.Vertices) {
			float f[] = {x.Position.X, x.Position.Y, x.Position.Z, x.Normal.X, x.Normal.Y, x.Normal.Z, x.TextureCoordinate.X, x.TextureCoordinate.Y};
			v = hash(f, sizeof(f), v);
		}
		for (uint32_t x : m.Indices) i = hash(&x, sizeof(x), i);
		printf("%s | %s | %s | %zu vertices %016llx | %zu indices %016llx\n", title, m.MeshName.c_str(), m.MeshMaterial.name.c_str(),
			m.Vertices.size(), (unsigned long long) v, m.Indices.size(), (unsigned long long) i);
	}
}

int main() {
	summary("m", "data/m.obj");
	summary("cube", "data/cube.obj");
	summary("multi", "data/multi.obj");
	writeGrid("build/grid.obj", 100);
	summary("grid", "build/grid.obj");
}
