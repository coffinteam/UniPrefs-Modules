# Input_OS39.module alone: make here, or make -C modules/AmigaOS3.9/Input_OS39 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
MODULES = Input_OS39
# input_os3x9.h, shared with Input_OS35
AP_INCS = ../../common
include $(UNIPREFS_SDK)/module.mk
