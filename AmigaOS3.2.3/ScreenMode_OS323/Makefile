# ScreenMode_OS323.module alone: make here, or make -C modules/AmigaOS3.2.3/ScreenMode_OS323 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
# screenmode_os3x.h (SM3X_OS 323) and ../../AmigaOS3.1.4/ScreenMode_OS314/sm314_card.h (SM323_CARD), shared with ScreenMode_OS314
AP_INCS = ../../common
MODULES = ScreenMode_OS323
include $(UNIPREFS_SDK)/module.mk
