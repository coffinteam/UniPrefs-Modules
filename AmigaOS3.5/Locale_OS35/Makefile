# Locale_OS35.module alone: make here, or make -C modules/AmigaOS3.5/Locale_OS35 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
MODULES = Locale_OS35
# locale_os3x9.h, shared with Locale_OS39
AP_INCS = ../../common
include $(UNIPREFS_SDK)/module.mk
