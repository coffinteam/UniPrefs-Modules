# Locale_OS323.module alone: make here, or make -C modules/AmigaOS3.2.3/Locale_OS323 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
MODULES = Locale_OS323
# locale_os3x.h, shared with Locale_OS314, Locale_OS31 and Locale_OS30
AP_INCS = ../../common
include $(UNIPREFS_SDK)/module.mk
