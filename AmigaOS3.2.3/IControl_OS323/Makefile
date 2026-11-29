# IControl_OS323.module alone: make here, or make -C modules/AmigaOS3.2.3/IControl_OS323 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
MODULES = IControl_OS323
# icontrol_art.h (the key images), shared with IControl_OS30/31/314
AP_INCS = ../../common
include $(UNIPREFS_SDK)/module.mk
