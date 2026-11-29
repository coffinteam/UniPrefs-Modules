# Time_OS31.module alone: make here, or make -C modules/AmigaOS3.1/Time_OS31 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
MODULES = Time_OS31
# time_os3x.h, shared by Time_OS31 and Time_OS30
AP_INCS = ../../common
include $(UNIPREFS_SDK)/module.mk
