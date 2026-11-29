# Palette_OS314.module alone: make here, or make -C modules/AmigaOS3.1.4/Palette_OS314 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
MODULES = Palette_OS314
# palette_os3x.h (PAL3_V31 = 1: 45.1 is 40.2 built again), shared with Palette_OS31 and Palette_OS30
AP_INCS = ../../common
include $(UNIPREFS_SDK)/module.mk
