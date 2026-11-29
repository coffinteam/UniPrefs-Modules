# WBPattern_OS323.module alone: make here, or make -C modules/AmigaOS3.2.3/WBPattern_OS323 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
MODULES = WBPattern_OS323
# wbpattern_os323.h (its pure code, also for tests/test_core.c), wbpattern_os314.h and wbpattern_os3x.h (helpers)
AP_INCS = ../../common
include $(UNIPREFS_SDK)/module.mk
