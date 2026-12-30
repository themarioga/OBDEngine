// Prints a summary of what the OBJ loader reads, to be compared with reference/obj.txt
#include <cstdint>

#include <objloader/OBJ_Loader.h>
#include "check.h"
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

// Every corner of every triangle has to be where the grid says
static void checkGrid(int n) {
	writeGrid("build/big.obj", n);
	objl::Loader loader;
	CHECK(loader.LoadFile("build/big.obj") && loader.LoadedMeshes.size() == 1);
	remove("build/big.obj");
	const objl::Mesh &m = loader.LoadedMeshes[0];
	CHECK(m.Vertices.size() == (size_t) n * n && m.Indices.size() == (size_t) (n - 1) * (n - 1) * 6);
	const int corners[6][2] = {{0, 0}, {0, 1}, {1, 0}, {1, 0}, {0, 1}, {1, 1}};
	size_t i = 0;
	for (int y = 0; y < n - 1; y++) for (int x = 0; x < n - 1; x++) for (auto &c : corners) {
		const objl::Vector3 &p = m.Vertices.at(m.Indices[i++]).Position;
		CHECK(p.X == x + c[0] && p.Z == y + c[1]);
	}
	printf("grid of %zu vertices: right\n", m.Vertices.size());
}

// The faces with more than three corners are divided into triangles
static void checkPolygons() {
	objl::Loader loader;
	CHECK(loader.LoadFile("data/shared.obj") && loader.LoadedMeshes.size() == 2);
	const std::vector<std::vector<unsigned>> expected = {{0, 1, 2, 0, 2, 3, 0, 1, 2}, {0, 1, 2, 0, 2, 3, 0, 3, 4}};
	for (int i = 0; i < 2; i++) CHECK(loader.LoadedMeshes[i].Indices == expected[i]);
}

// Each mesh takes the last usemtl before its faces, also from another group. The one without any has no material
static void checkMaterials() {
	struct { const char *path; std::vector<std::string> materials; } files[] = {
		{"data/usemtl.obj", {"", "red", "red", "missing"}}, {"data/manyusemtl.obj", {"red"}}
	};
	for (auto &f : files) {
		objl::Loader loader;
		CHECK(loader.LoadFile(f.path) && loader.LoadedMeshes.size() == f.materials.size());
		for (size_t i = 0; i < f.materials.size(); i++) CHECK(loader.LoadedMeshes[i].MeshMaterial.name == f.materials[i]);
	}
}

int main() {
	START();
	summary("m", "data/m.obj");
	summary("cube", "data/cube.obj");
	summary("multi", "data/multi.obj");
	writeGrid("build/grid.obj", 100);
	summary("grid", "build/grid.obj");
	summary("zeros", "data/zeros.obj"); // 0 and -0 are the same vertex
	checkPolygons();
	checkMaterials();
	checkGrid(250);
	checkGrid(300); // More than 65536 vertices
	PASS();
}
