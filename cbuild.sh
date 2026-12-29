#!/bin/bash

if [ $# -gt 0 -a "$1" = "-h" ] ; then
    echo "Usage: $0"
    exit 0
fi

rm -rf build a.out
cmake -S . -B build 
cmake --build build
ctest --test-dir build --rerun-failed --output-on-failure
