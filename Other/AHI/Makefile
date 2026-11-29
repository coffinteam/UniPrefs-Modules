# AHI.module alone: make here, or make -C modules/Other/AHI from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
MODULES = AHI
# soft-float doubles (libnix libm: MathIeeeDoubBasBase, opened by the module)
AP_LIBS_AHI = -lm
include $(UNIPREFS_SDK)/module.mk
