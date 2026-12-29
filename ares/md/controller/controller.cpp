#include <md/md.hpp>
#include <thread>

//controller/link-cable.cpp: shared memory between two windows
#if defined(PLATFORM_WINDOWS)
extern "C" {   //(without windows.h, whose macros the cores do not take)
  __declspec(dllimport) void* __stdcall CreateFileMappingA(void*, void*, unsigned long, unsigned long, unsigned long, const char*);
  __declspec(dllimport) void* __stdcall MapViewOfFile(void*, unsigned long, unsigned long, unsigned long, size_t);
  __declspec(dllimport) void* __stdcall OpenProcess(unsigned long, int, unsigned long);
  __declspec(dllimport) int __stdcall GetExitCodeProcess(void*, unsigned long*);
  __declspec(dllimport) int __stdcall CloseHandle(void*);
  __declspec(dllimport) unsigned long __stdcall GetCurrentProcessId(void);
}
#else
#include <signal.h>
#endif

namespace ares::MegaDrive {

#include "link-cable.cpp"
#include "port.cpp"
#include "control-pad/control-pad.cpp"
#include "fighting-pad/fighting-pad.cpp"
#include "mega-mouse/mega-mouse.cpp"

}
