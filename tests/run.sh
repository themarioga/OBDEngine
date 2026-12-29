#!/bin/sh
# Runs one test and prints its output only if it fails
name=${2:-$(basename "$1")}
output=$(timeout 120 "./$1" "$2" 2>&1) && echo "ok   $name" && exit 0
echo "FAIL $name"
echo "$output" | tail -n 40
exit 1
