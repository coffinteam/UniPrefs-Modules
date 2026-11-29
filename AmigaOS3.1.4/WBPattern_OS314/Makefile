# WBPattern_OS314.module alone: make here, or make -C modules/AmigaOS3.1.4/WBPattern_OS314 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
MODULES = WBPattern_OS314
# wbpattern_os314.h (its pure code, also for tests/test_core.c) and wbpattern_os3x.h's hex helpers
AP_INCS = ../../common
include $(UNIPREFS_SDK)/module.mk
