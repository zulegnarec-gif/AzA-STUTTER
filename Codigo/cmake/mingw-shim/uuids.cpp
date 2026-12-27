// MSVC resuelve __uuidof sobre ComSmartPtr<T>; MinGW necesita estas especializaciones.
#include <windows.h>
#include <dxgi.h>
namespace juce { template <class T> class ComSmartPtr; }
template <> const GUID& __mingw_uuidof<juce::ComSmartPtr<IDXGIDevice>>()  { return __mingw_uuidof<IDXGIDevice>(); }
template <> const GUID& __mingw_uuidof<juce::ComSmartPtr<IDXGISurface>>() { return __mingw_uuidof<IDXGISurface>(); }
