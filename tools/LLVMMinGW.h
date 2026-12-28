#pragma once
// JUCE 8.0.12 only detects Windows pointer width under the MSVC ABI.
// The experimental cross-build targets only LLVM-MinGW x64 with UCRT.
#if !defined(__clang__) || !defined(__MINGW64__) || !defined(__x86_64__)
#error "Use LLVM-MinGW x64 or build natively with Visual Studio"
#endif
#define JUCE_64BIT 1
#pragma push_macro("__MINGW32__")
#undef __MINGW32__
#include <juce_core/system/juce_TargetPlatform.h>
#pragma pop_macro("__MINGW32__")
#ifdef __cplusplus
static_assert(sizeof(void*) == 8);
// Missing in the pinned MinGW headers. Windows SDK uiautomationcore.h
// and d2d1effects.h define these property values.
inline constexpr int CaretPosition_Unknown = 0;
inline constexpr int CaretPosition_EndOfLine = 1;
inline constexpr int CaretPosition_BeginningOfLine = 2;
inline constexpr unsigned D2D1_SATURATION_PROP_SATURATION = 0;

// JUCE passes smart pointers to __uuidof in its Direct2D backend.
// MinGW emulates __uuidof using the exact argument type.
#pragma push_macro("_WIN32_WINNT")
#include <guiddef.h>
#pragma pop_macro("_WIN32_WINNT")
namespace juce { template <class> class ComSmartPtr; }
struct IDXGISurface;
struct IDXGIDevice;
extern "C" const GUID IID_IDXGISurface;
extern "C" const GUID IID_IDXGIDevice;
template<> constexpr const GUID& __mingw_uuidof<juce::ComSmartPtr<IDXGISurface>>() {
    return IID_IDXGISurface;
}
template<> constexpr const GUID& __mingw_uuidof<juce::ComSmartPtr<IDXGIDevice>>() {
    return IID_IDXGIDevice;
}
#endif
