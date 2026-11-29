# Input_OS35.module alone: make here, or make -C modules/AmigaOS3.5/Input_OS35 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
MODULES = Input_OS35
# input_os3x9.h (INPUT_OS35), shared with Input_OS39 (3.5's 44.16 is the same program as 45.1)
AP_INCS = ../../common
include $(UNIPREFS_SDK)/module.mk
