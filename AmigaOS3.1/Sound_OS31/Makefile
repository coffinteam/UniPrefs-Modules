# Sound_OS31.module alone: make here, or make -C modules/AmigaOS3.1/Sound_OS31 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
MODULES = Sound_OS31
# sound_os3x.h, shared with Sound_OS30
AP_INCS = ../../common
include $(UNIPREFS_SDK)/module.mk
