configure:
	cmake -S . -B build/mtx/NiriQS -G Ninja

install:
	ninja -C build/mtx/NiriQS/
	cmake --install build/mtx/NiriQS --prefix /home/shin/.dotfiles/dot-config/quickshell/built

