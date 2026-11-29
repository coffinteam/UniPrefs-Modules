# ReAction_OS35.module alone: make here, or make -C modules/AmigaOS3.5/ReAction_OS35 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
MODULES = ReAction_OS35
# reaction_os3x9.h, shared with ReAction_OS39 (3.9's 45.1 is the same editor plus a Test button)
AP_INCS = ../../common
include $(UNIPREFS_SDK)/module.mk
