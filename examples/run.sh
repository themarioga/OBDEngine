#!/bin/sh
# Compiles and runs the examples. Without arguments it asks which one: see usage
# The variables of the Makefile (DEPS, AABBTREE, GL_LIBS, LDFLAGS...) are taken from the environment
cd "$(dirname "$0")" || exit 1

usage() {
	cat <<'END'
Uso: ./run.sh [-b] [ejemplo] [argumentos del ejemplo]

  ./run.sh              muestra la lista y pregunta
  ./run.sh 4            por número
  ./run.sh lights       por nombre, o parte de él
  ./run.sh 15 /ruta/mi.mp4   con argumentos (rutas absolutas o desde examples/)
  ./run.sh all          todos, uno tras otro (se pasa al siguiente al cerrar)
  ./run.sh -b [4]       solo compila uno, o todos menos el de vídeo
  ./run.sh -l           lista los ejemplos

Si las cabeceras no están en el sistema: DEPS="/ruta/include" ./run.sh 4
END
}

fail() {
	echo "Error: $*" >&2
	exit 1
}

examples() {
	for file in [0-9]*.cpp; do echo "${file%.cpp}"; done
}

# Prints the full name of an example from its number or part of its name
find_example() {
	case $1 in
		*[!0-9]*) found=$(examples | grep -xF -- "$1" || examples | grep -iF -- "$1") ;;
		?) found=$(examples | grep "^0$1_") ;;
		*) found=$(examples | grep "^$1_") ;;
	esac
	[ -n "$found" ] || fail "no hay ningún ejemplo '$1'. Con -l se listan"
	[ "$(echo "$found" | wc -l)" -eq 1 ] || fail "'$1' puede ser:" $found
	echo "$found"
}

check_dependencies() {
	command -v make >/dev/null || fail "falta make (sudo apt install make)"
	command -v "${CXX:-g++}" >/dev/null || fail "falta el compilador ${CXX:-g++} (sudo apt install g++)"
	missing=
	flags=
	# DEPS has several folders, separated by spaces
	for folder in $DEPS; do flags="$flags -isystem $folder"; done
	for header in GLFW/glfw3.h GL/gl.h glm/glm.hpp nlohmann/json.hpp libavformat/avformat.h; do
		echo "#include <$header>" | "${CXX:-g++}" -std=c++11 -E -x c++ $flags - >/dev/null 2>&1 || missing="$missing $header"
	done
	[ -z "$missing" ] && return
	echo "Faltan cabeceras:$missing" >&2
	echo "En Debian y Ubuntu:" >&2
	sed -n '/^sudo apt/,/^```/{/^```/!p;}' README.md >&2
	fail "instálalas, o indica su carpeta con DEPS"
}

# The example with video needs the engine compiled in another way
build() {
	case $1 in
		*_video) set -- "build/$1" VIDEO=1 ;;
		all) ;;
		*) set -- "build/$1" ;;
	esac
	make -j"$(nproc 2>/dev/null || echo 2)" "$@" || fail "no se ha podido compilar"
}

run_example=1
case $1 in
	-h|--help) usage; exit ;;
	-l|--list) examples; exit ;;
	-b|--build) run_example=; shift; [ $# -gt 0 ] || set -- all ;;
	-*) usage >&2; exit 1 ;;
esac

if [ $# -eq 0 ]; then
	[ -t 0 ] || { usage >&2; exit 1; }
	examples
	printf 'Ejemplo (número o nombre): '
	read -r answer && [ -n "$answer" ] || exit 1
	set -- "$answer"
fi

if [ "$1" = all ]; then
	check_dependencies
	build all
	[ -n "$run_example" ] || exit 0
	failed=
	for name in $(examples | grep -v '_video$'); do
		echo "== $name"
		"./build/$name" || failed="$failed $name"
	done
	[ -z "$failed" ] || fail "han fallado:$failed"
	exit 0
fi

name=$(find_example "$1") || exit 1
shift
check_dependencies
build "$name"
[ -z "$run_example" ] || exec "./build/$name" "$@"
