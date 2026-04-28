
TARGET ?= TARGET_VSTx50

all:
	@mkdir -p build
	@gcc -DTARGET=$(TARGET) -I. -Ilib -g -Wall -Wno-unused-variable -Wno-unused-function -o build/prog test.c elf.c crc.c region.c srec.c
	@build/prog