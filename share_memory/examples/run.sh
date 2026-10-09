cd ..
cmake --fresh -S . -B build
cmake --build build

./build/examples/server1.elf > server1.log &
./build/examples/server2.elf > server2.log &
echo "finish"