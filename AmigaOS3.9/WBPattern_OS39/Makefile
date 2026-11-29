# WBPattern_OS39.module alone: make here, or make -C modules/AmigaOS3.9/WBPattern_OS39 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
MODULES = WBPattern_OS39
# wbpattern_os35.h (the pure code it shares with WBPattern_OS35, also for tests/test_core.c)
AP_INCS = ../../common
include $(UNIPREFS_SDK)/module.mk
