# PrinterGfx_OS323.module alone: make here, or make -C modules/AmigaOS3.2.3/PrinterGfx_OS323 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
AP_INCS = ../../common
MODULES = PrinterGfx_OS323
include $(UNIPREFS_SDK)/module.mk
