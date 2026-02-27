build:
	cmake -S . -B build/mtx/NiriQS -G Ninja
	ninja -C build/mtx/NiriQS/

install:
	cmake --install build/mtx/NiriQS --prefix /home/shin/.dotfiles/dot-config/quickshell/built

