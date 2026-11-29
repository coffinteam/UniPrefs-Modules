# Time_OS323.module alone: make here, or make -C modules/AmigaOS3.2.3/Time_OS323 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
MODULES = Time_OS323
# time_os3x.h, shared with Time_OS314, Time_OS31 and Time_OS30 (3.2.3's 47.8 has the same Time logic as 45.1)
AP_INCS = ../../common
include $(UNIPREFS_SDK)/module.mk
