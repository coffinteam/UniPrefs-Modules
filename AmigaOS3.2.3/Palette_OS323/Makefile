# Palette_OS323.module alone: make here, or make -C modules/AmigaOS3.2.3/Palette_OS323 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
MODULES = Palette_OS323
# palette_os3x.h with PAL3_V31 = 1 and PAL3_V47 = 1 (47.22), shared with Palette_OS314, Palette_OS31, Palette_OS30
AP_INCS = ../../common
include $(UNIPREFS_SDK)/module.mk
