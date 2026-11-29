# Printer_OS39.module alone: make here, or make -C modules/AmigaOS3.9/Printer_OS39 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
MODULES = Printer_OS39
# printer_os3x9.h, shared with Printer_OS35 (AmigaOS 3.5's Printer 44.20 is the same source)
AP_INCS = ../../common
include $(UNIPREFS_SDK)/module.mk
