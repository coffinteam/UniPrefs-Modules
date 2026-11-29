# WBPattern_OS35.module alone: make here, or make -C modules/AmigaOS3.5/WBPattern_OS35 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
MODULES = WBPattern_OS35
# wbpattern_os35.h (its pure code, also for tests/test_core.c)
AP_INCS = ../../common
include $(UNIPREFS_SDK)/module.mk
