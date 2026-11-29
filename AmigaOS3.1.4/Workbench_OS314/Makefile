# Workbench_OS314.module alone: make here, or make -C modules/AmigaOS3.1.4/Workbench_OS314 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
AP_INCS = ../../common
MODULES = Workbench_OS314
include $(UNIPREFS_SDK)/module.mk
