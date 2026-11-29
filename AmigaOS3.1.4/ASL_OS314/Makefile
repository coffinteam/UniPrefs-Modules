# ASL_OS314.module alone: make here, or make -C modules/AmigaOS3.1.4/ASL_OS314 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
MODULES = ASL_OS314
# asl_os3x.h, shared with ASL_OS323
AP_INCS = ../../common
include $(UNIPREFS_SDK)/module.mk
