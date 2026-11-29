# Palette_OS39.module alone: make here, or make -C modules/AmigaOS3.9/Palette_OS39 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
MODULES = Palette_OS39
# palette_os39.h, shared with Palette_OS35 (the same 44.16 binary)
AP_INCS = ../../common
include $(UNIPREFS_SDK)/module.mk
