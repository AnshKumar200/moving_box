# Moving Box
basic client server socket implementation

```bash
mkdir build && cd build
cmake ..
make -j$(nproc)

./server

./client 127.0.0.1 9000 p1
./client 127.0.0.1 9000 p2
```
