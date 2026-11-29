# PrinterPS_OS314.module alone: make here, or make -C modules/AmigaOS3.1.4/PrinterPS_OS314 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
MODULES = PrinterPS_OS314
# printerps_os3x.h (PS3_OS 314), shared with PrinterPS_OS31 and PrinterPS_OS30
AP_INCS = ../../common
include $(UNIPREFS_SDK)/module.mk
