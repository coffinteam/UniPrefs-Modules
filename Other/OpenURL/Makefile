# OpenURL.module alone: make here, or make -C modules/Other/OpenURL from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
MODULES = OpenURL
# OpenURL's headers, shipped with DefBrowser
AP_INCS = openurl-sdk
include $(UNIPREFS_SDK)/module.mk
