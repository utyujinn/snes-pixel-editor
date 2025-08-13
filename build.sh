#!/usr/bin/env bash
rm build -rf
mkdir build
cmake . -B build
make -C build
./build/src/ColorPaletteApp
