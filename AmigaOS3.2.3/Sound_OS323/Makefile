# Sound_OS323.module alone: make here, or make -C modules/AmigaOS3.2.3/Sound_OS323 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
MODULES = Sound_OS323
# sound_os3x.h (SND3_OS 323), shared with Sound_OS314, Sound_OS31 and Sound_OS30
AP_INCS = ../../common
include $(UNIPREFS_SDK)/module.mk
