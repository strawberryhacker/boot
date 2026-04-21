
all:
	@mkdir -p build
	@gcc -I. -g -Wall -Wno-unused-variable -Wno-unused-function -o build/prog main.c elf.c region.c
	@build/prog