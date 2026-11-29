# UniPrefs modules

The modules of [UniPrefs](https://github.com/TuKo1982/UniPrefs), the unified preferences program for AmigaOS 3.x
and ApolloOS. Each module is one preferences page (`<Name>.module`).

## Install

You do not need to download anything here by hand: UniPrefs installs and updates its modules from the latest
release of this repository (page **Modules**, *Check online*, then *Install selected* or *Update all*). At its
first start it offers to download the modules of the installed system.

The program itself, its About and Modules pages come from the UniPrefs repository; this repository holds every
other module. Both repositories can be changed in UniPrefs' Modules page.

## Sources

- `<group>/<Name>/`: one folder per module, with its own `Makefile`, in one folder per operating system
  (`AmigaOS3.0` ... `AmigaOS3.9`, `Other`): `make` builds `<Name>.module`, `make check` checks it on the build
  machine. `make` at the top builds them all.
- `common/`: headers several modules share. `text/`: the text modules (nothing to compile).

The Makefiles use the SDK of the UniPrefs repository, cloned beside this one:

    git clone https://github.com/TuKo1982/UniPrefs
    git clone https://github.com/coffinteam/UniPrefs-Modules
    cd UniPrefs-Modules && make

(or `make UNIPREFS_SDK=/path/to/UniPrefs`). Cross compiler: GCC 6.5 for m68k-amigaos (ApolloCrossDev) with
libnix, found in `$(HOME)/ApolloCrossDev/Compilers/GCC-6.50-Dev`, else in the PATH. How to write a module: SDK.md
in the UniPrefs repository.
