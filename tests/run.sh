#!/bin/sh
# Runs one test and prints its output only if it fails
output=$(timeout 120 "./$1" "$2" 2>&1) && echo "ok   $2" && exit 0
echo "FAIL $2"
echo "$output" | tail -n 40
exit 1
