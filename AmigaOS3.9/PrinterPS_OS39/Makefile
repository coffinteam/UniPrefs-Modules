# PrinterPS_OS39.module alone: make here, or make -C modules/AmigaOS3.9/PrinterPS_OS39 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
MODULES = PrinterPS_OS39
# printerps_os3x.h (the 40.3 number formatter, PS3_PURE_ONLY) and printerps_os3x9.h (the preview), shared with
# PrinterPS_OS35
AP_INCS = ../../common
include $(UNIPREFS_SDK)/module.mk
