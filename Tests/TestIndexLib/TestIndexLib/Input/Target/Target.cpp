//What TestWorkspaceIndexTarget indexes: a function for each macro a compiler defines itself.
#ifdef __LIBC65__
#include <Only65.h>
#endif


int Always(void) { return 0; }


#ifdef _WIN32
int OnHost(void) { return 1; }
#endif


//Only Linux's headers have it (TestWorkspaceIndexTarget makes them).
#ifdef __linux__
#include <OnlyLinux.h>
int OnLinux(void) { return 5; }
#endif


//GCC's <limits.h> is made of macros g++ defines itself (TestWorkspaceIndexTarget makes one like it).
#ifdef __linux__
#include <limits.h>
#if (CHAR_BIT == 8) && (SCHAR_MAX == 0x7f) && (SHRT_MAX == 0x7fff) && (INT_MAX == 0x7fffffff)
int WithLinuxLimits(void) { return 9; }
#endif
#if (LONG_MAX == 0x7fffffffffffffffL) && (LLONG_MAX == 0x7fffffffffffffffLL)
int WithLinuxLongLimits(void) { return 10; }
#endif
#endif


//The project's own, in its GCC-x64 configuration alone.
#ifdef LINUX_GNU
int WithLinuxDefine(void) { return 6; }
#endif


#ifdef __W65C816__
int OnW65C816(void) { return 2; }
#endif


#ifdef __65C64__
int On65C64(void) { return 3; }
#endif


#ifdef __W65C816_ASSEMBLY__
int WithAssembly(void) { return 4; }
#endif


//The machine the platform's programs run on: hcp65build defines one of them for every unit.
#ifdef __HCP65__
int OnHCP65(void) { return 7; }
#endif


#ifdef __SFT65__
int OnSFT65(void) { return 8; }
#endif
