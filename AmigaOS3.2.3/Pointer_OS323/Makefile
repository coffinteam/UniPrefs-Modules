# Pointer_OS323.module alone: make here, or make -C modules/AmigaOS3.2.3/Pointer_OS323 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
MODULES = Pointer_OS323
# pointer_art.h (the default pointers), shared with Pointer_OS30/31/314/35/39
AP_INCS = ../../common
include $(UNIPREFS_SDK)/module.mk
