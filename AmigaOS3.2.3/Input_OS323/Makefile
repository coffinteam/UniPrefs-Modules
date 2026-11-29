# Input_OS323.module alone: make here, or make -C modules/AmigaOS3.2.3/Input_OS323 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
MODULES = Input_OS323
# input_os3x.h (IN3X_OS 323), shared with Input_OS314, Input_OS31 and Input_OS30
AP_INCS = ../../common
include $(UNIPREFS_SDK)/module.mk
