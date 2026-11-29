# Font_OS314.module alone: make here, or make -C modules/AmigaOS3.1.4/Font_OS314 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
# font_os3x.h, shared with Font_OS31 and Font_OS30 (3.1.4's 45.1 has the logic of 40.2)
AP_INCS = ../../common
MODULES = Font_OS314
include $(UNIPREFS_SDK)/module.mk
