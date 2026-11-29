# IControl_OS30.module alone: make here, or make -C modules/AmigaOS3.0/IControl_OS30 from UniPrefs' top
UNIPREFS_SDK ?= ../../../UniPrefs
PREFIX ?= $(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev
AP_CC ?= $(firstword $(wildcard $(PREFIX)/bin/m68k-amigaos-gcc) m68k-amigaos-gcc)
MODULES = IControl_OS30
# icontrol_os3x.h, shared by IControl_OS31 and IControl_OS30
AP_INCS = ../../common
include $(UNIPREFS_SDK)/module.mk
