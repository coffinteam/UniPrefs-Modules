# ScreenMode_OS39.module alone: make here, or make -C modules/AmigaOS3.9/ScreenMode_OS39 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
# screenmode_os35.h (and the pure part of screenmode_os3x.h)
AP_INCS = ../../common
MODULES = ScreenMode_OS39
include $(UNIPREFS_SDK)/module.mk
