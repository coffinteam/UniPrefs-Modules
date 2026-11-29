# Font_OS35.module alone: make here, or make -C modules/AmigaOS3.5/Font_OS35 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
MODULES = Font_OS35
# font_os39.h, shared with Font_OS39 (AmigaOS 3.5's Font 44.21 has the same code for this page)
AP_INCS = ../../common
include $(UNIPREFS_SDK)/module.mk
