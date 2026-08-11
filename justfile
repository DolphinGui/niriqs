build:
    cmake -S . -B build/mtx/NiriQS -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo
    cmake --build build/mtx/NiriQS

install:
    cmake --build build/mtx/NiriQS --config RelWithDebInfo
    cmake --install build/mtx/NiriQS --prefix /home/shin/.dotfiles/dot-config/quickshell/built

test *FLAGS:
    cmake --build build/mtx/NiriQS
    ctest --test-dir build/mtx/NiriQS/ {{FLAGS}}
