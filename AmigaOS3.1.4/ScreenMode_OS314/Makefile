# ScreenMode_OS314.module alone: make here, or make -C modules/AmigaOS3.1.4/ScreenMode_OS314 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
# screenmode_os3x.h (SM3X_OS 314), shared with ScreenMode_OS31 and ScreenMode_OS30
AP_INCS = ../../common
MODULES = ScreenMode_OS314
include $(UNIPREFS_SDK)/module.mk
