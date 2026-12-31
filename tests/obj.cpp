// Prints a summary of what the OBJ loader reads, to be compared with reference/obj.txt
#include <cmath>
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

static objl::Vector3 area(const objl::Vector3 &a, const objl::Vector3 &b, const objl::Vector3 &c) {
	return objl::math::CrossV3(b - a, c - a);
}

// The triangles fill the face, without going out of it: all of them look at the same side, and their areas add up
static void checkConcave() {
	objl::Loader loader;
	CHECK(loader.LoadFile("data/concave.obj") && loader.LoadedMeshes.size() == 8);
	const double expected[] = {5, 5, 5, 5 * 1.5, 10 * 2 * 0.7 * std::sin(3.14159265 / 5) / 2, 12, 5e-6};
	for (int i = 0; i < 7; i++) {
		const objl::Mesh &m = loader.LoadedMeshes[i];
		objl::Vector3 whole;
		double sum = 0;
		auto p = [&](size_t k) { return m.Vertices.at(m.Indices.at(k)).Position; };
		for (size_t k = 0; k < m.Indices.size(); k += 3) whole = whole + area(p(k), p(k + 1), p(k + 2));
		for (size_t k = 0; k < m.Indices.size(); k += 3) {
			objl::Vector3 a = area(p(k), p(k + 1), p(k + 2));
			CHECK(objl::math::DotV3(a, whole) > 0);
			sum += objl::math::MagnitudeV3(a) / 2;
		}
		CHECK(std::abs(sum - expected[i]) < 0.02 * expected[i]);
	}
	// It has no right answer, but it is drawn
	CHECK(loader.LoadedMeshes[7].Indices.size() == 9);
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

// Without normals in the file, the ones of each face look at whoever sees its corners counterclockwise
static void checkNormals() {
	objl::Loader loader;
	CHECK(loader.LoadFile("data/nonormals.obj") && loader.LoadedMeshes.size() == 2);
	// A cube around the origin: outwards
	CHECK(loader.LoadedMeshes[0].Vertices.size() == 24);
	for (auto &v : loader.LoadedMeshes[0].Vertices) {
		CHECK(objl::math::DotV3(v.Position, v.Normal) > 0 && std::abs(objl::math::MagnitudeV3(v.Normal) - 1) < 1e-5);
	}
	// The first corner goes inwards, or the first three are in a line
	for (auto &v : loader.LoadedMeshes[1].Vertices) CHECK(v.Normal == objl::Vector3(0, 0, 1));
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
	checkConcave();
	checkMaterials();
	checkNormals();
	checkGrid(250);
	checkGrid(300); // More than 65536 vertices
	PASS();
}
