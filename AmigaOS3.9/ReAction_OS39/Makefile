# ReAction_OS39.module alone: make here, or make -C modules/AmigaOS3.9/ReAction_OS39 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
MODULES = ReAction_OS39
# reaction_os3x9.h, shared with ReAction_OS35 (3.5's 44.10 is the same editor without the Test button)
AP_INCS = ../../common
include $(UNIPREFS_SDK)/module.mk
