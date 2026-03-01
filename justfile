configure:
	cmake -S . -B build/mtx/NiriQS -G Ninja

install:
	cmake --build build/mtx/NiriQS --config Release
	cmake --install build/mtx/NiriQS --prefix /home/shin/.dotfiles/dot-config/quickshell/built

test:
	ninja -C build/mtx/NiriQS/ test

