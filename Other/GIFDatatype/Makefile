# GIFDatatype.module alone: make here, or make -C modules/Other/GIFDatatype from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
MODULES = GIFDatatype
# akdt.h, shared with the other AK datatypes
AP_INCS = ../../common
include $(UNIPREFS_SDK)/module.mk
