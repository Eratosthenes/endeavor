#!/bin/bash
set -e

echo "🧹 Nuking build and dev install..."

rm -rf build
rm -rf ~/endeavour-dev

echo "🔧 Reconfiguring Meson..."

meson setup build --prefix=$HOME/endeavour-dev

echo "🔨 Building..."

meson compile -C build

echo "📦 Installing to ~/endeavour-dev..."

meson install -C build
