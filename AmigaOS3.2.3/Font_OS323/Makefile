# Font_OS323.module alone: make here, or make -C modules/AmigaOS3.2.3/Font_OS323 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
# font_os3x.h, shared with Font_OS314, Font_OS31 and Font_OS30 (F3X_OS 323: 3.2.3 47.13)
AP_INCS = ../../common
MODULES = Font_OS323
include $(UNIPREFS_SDK)/module.mk
