# Font_OS39.module alone: make here, or make -C modules/AmigaOS3.9/Font_OS39 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
# font_os39.h, shared with Font_OS35 (AmigaOS 3.5 Font 44.21 has the same code for this page)
AP_INCS = ../../common
MODULES = Font_OS39
include $(UNIPREFS_SDK)/module.mk
