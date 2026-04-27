rm -rf ./build 2>/dev/null
cmake -S . -B ./build -DBUILD_TESTS=ON -DCMAKE_INSTALL_PREFIX=./build/install
cmake --build ./build
cmake --install ./build
