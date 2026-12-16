// =============================================================================
// PMI.h
//
// Public interface of the PMI (Product and Manufacturing Information) module.
//
// Library type : DYNAMIC library (PMI.dll + import library PMI.lib)
// Linking      : IMPLICIT (load-time) dynamic linking. CADApp.exe links
//                against PMI.lib; the Windows loader maps PMI.dll into the
//                process at startup, before main() runs.
// Runtime      : PMI.dll MUST be present, otherwise CADApp.exe fails to start.
// =============================================================================
#pragma once


// -----------------------------------------------------------------------------
// Import / export switch
//
//  * While building PMI.dll, CMake defines PMI_BUILD (see DEFINE_SYMBOL in
//    CMakeLists.txt)  ->  PMI_API = __declspec(dllexport)
//    The compiler marks the symbols for export; link.exe then writes them to
//    the DLL export table and generates PMI.lib (import lib) + PMI.exp.
//
//  * While building a consumer (CADApp.exe), PMI_BUILD is NOT defined
//                      ->  PMI_API = __declspec(dllimport)
//    The compiler emits calls through the import address table (__imp_...)
//    which the Windows loader patches when PMI.dll is loaded.
//
// These attributes do NOT load anything by themselves; loading is a separate
// runtime step performed by the Windows loader.
// -----------------------------------------------------------------------------
#ifdef PMI_BUILD
    #define PMI_API __declspec(dllexport)
#else
    #define PMI_API __declspec(dllimport)
#endif


// Exporting the whole class exports every member function. Because this is a
// C++ class, the exported names are MSVC-mangled (e.g. ?displayPMI@PMI@@SAXXZ);
// consumers must therefore be built with a compatible MSVC toolset.
class PMI_API PMI
{
public:
    // Pure utility class: only static members, never instantiated.
    PMI() = delete;


    // Creates a new dimension annotation with the given value.
    // Throws std::invalid_argument if value is not a positive finite number.
    // (Throwing across the DLL boundary is safe here because the DLL and the
    //  EXE are built by the same toolset and share the dynamic CRT, /MD.)
    static void createDimension(double value);


    // Makes all PMI annotations visible and prints them.
    static void displayPMI();


    // Hides all PMI annotations.
    static void hidePMI();
};





