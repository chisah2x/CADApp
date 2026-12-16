// =============================================================================
// Export.h
//
// Public interface of the optional Export plugin.
//
// Library type : DYNAMIC library (Export.dll), built as a CMake MODULE library
// Linking      : EXPLICIT (run-time) dynamic linking. CADApp.exe does NOT link
//                against Export.lib. It calls LoadLibraryW() / GetProcAddress()
//                only when the user asks for an export.
// Runtime      : Export.dll is optional. If it is missing, CADApp.exe keeps
//                running and reports that export is unavailable.
//
// The signatures are illustrative and are not real NX APIs.
// =============================================================================
#pragma once


// Import / export switch (same pattern as PMI.h).
// EXPORT_BUILD is defined by CMake only while compiling Export.dll.
#ifdef EXPORT_BUILD
    #define EXPORT_API __declspec(dllexport)
#else
    #define EXPORT_API __declspec(dllimport)
#endif


// extern "C" disables C++ name mangling, so the DLL export table contains the
// plain names "exportJT" and "exportSTEP". That is what makes
//     GetProcAddress(module, "exportJT")
// straightforward and independent of the compiler that built the caller.
//
// Contract for all functions below:
//   * filePath must be a non-null, non-empty, NUL-terminated path.
//   * Return true on success, false on failure.
//   * They never throw: C++ exceptions must not cross a C interface.
extern "C"
{
    // Exports the current model to a JT file.
    EXPORT_API bool exportJT(const char* filePath);


    // Exports the current model to a STEP (ISO 10303-21) file.
    EXPORT_API bool exportSTEP(const char* filePath);
}



