# Time_OS314.module alone: make here, or make -C modules/AmigaOS3.1.4/Time_OS314 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
MODULES = Time_OS314
# time_os3x.h, shared with Time_OS31 and Time_OS30 (3.1.4's 45.1 has the same logic as 39.1)
AP_INCS = ../../common
include $(UNIPREFS_SDK)/module.mk
