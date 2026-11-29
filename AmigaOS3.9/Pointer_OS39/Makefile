# Pointer_OS39.module alone: make here, or make -C modules/AmigaOS3.9/Pointer_OS39 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
MODULES = Pointer_OS39
# pointer_os3x9.h, shared with Pointer_OS35 (44.20 is 3.5's 44.17 but for three places)
AP_INCS = ../../common
include $(UNIPREFS_SDK)/module.mk
