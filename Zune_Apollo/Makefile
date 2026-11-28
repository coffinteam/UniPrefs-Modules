# Zune_Apollo.module alone: make here, or make -C modules/Zune_Apollo from UniPrefs' top
UNIPREFS_SDK ?= ../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
MODULES = Zune_Apollo
include $(UNIPREFS_SDK)/module.mk
