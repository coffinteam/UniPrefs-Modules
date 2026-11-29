# PrinterPS_OS323.module alone: make here, or make -C modules/AmigaOS3.2.3/PrinterPS_OS323 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
MODULES = PrinterPS_OS323
# printerps_os3x.h (PS3_OS 323), shared with PrinterPS_OS314, PrinterPS_OS31 and PrinterPS_OS30
AP_INCS = ../../common
include $(UNIPREFS_SDK)/module.mk
