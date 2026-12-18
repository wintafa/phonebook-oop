#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="$(brew --prefix qtbase)" \
  -DICU_ROOT="$(brew --prefix icu4c@79)" \
  -DPostgreSQL_ROOT="$(brew --prefix postgresql@16)"
cmake --build build -j 4
exec ./build/phonebook_gui --config "${1:-config/file.conf}"
