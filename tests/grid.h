// Writes the OBJ of a grid of n x n vertices
#pragma once

#include <cstdio>
#include <string>

static void writeGrid(std::string path, int n) {
	FILE *f = fopen(path.c_str(), "w");
	fprintf(f, "o grid\n");
	for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {
		fprintf(f, "v %d %d %d\nvt %g %g\n", x, (x * y) % 7, y, x / (float) n, y / (float) n);
	}
	fprintf(f, "vn 0 1 0\n");
	for (int y = 0; y < n - 1; y++) for (int x = 0; x < n - 1; x++) {
		int a = y * n + x + 1, b = a + 1, c = a + n, d = c + 1;
		fprintf(f, "f %d/%d/1 %d/%d/1 %d/%d/1\nf %d/%d/1 %d/%d/1 %d/%d/1\n", a, a, c, c, b, b, b, b, c, c, d, d);
	}
	fclose(f);
}
