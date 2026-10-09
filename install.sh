cmake --fresh -B build \
  -DCMAKE_INSTALL_PREFIX="$PWD/local_lib"
cmake --build build --target install