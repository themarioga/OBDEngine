// The engine reports its errors with exit(0), so a test only passes if it reaches PASS()
#pragma once

#include <cstdio>
#include <cstdlib>

static bool passed = false;

static void failUnlessPassed() {
	if (passed) return;
	fflush(stdout);
	_Exit(1);
}

#define CHECK(condition) do { \
	if (!(condition)) { \
		printf("%s:%d: %s\n", __FILE__, __LINE__, #condition); \
		exit(1); \
	} \
} while (0)

#define START() atexit(failUnlessPassed)
#define PASS() do { passed = true; } while (0)
