# Palette_OS31.module alone: make here, or make -C modules/AmigaOS3.1/Palette_OS31 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
MODULES = Palette_OS31
# palette_os3x.h, shared with Palette_OS30
AP_INCS = ../../common
include $(UNIPREFS_SDK)/module.mk
