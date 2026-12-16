// =============================================================================
// Geometry.h
//
// Public interface of the Geometry module.
//
// Library type : STATIC library (Geometry.lib)
// Linking      : The object code is copied into CADApp.exe at link time.
// Runtime      : No Geometry.lib / Geometry.dll is needed when CADApp.exe runs.
//
// Note there is NO __declspec(dllexport/dllimport) here: symbols of a static
// library are resolved directly by the linker from the .obj members inside
// Geometry.lib, so no import/export decoration is required.
// =============================================================================
#pragma once


class Geometry
{
public:
    // Pure utility class: only static members, never instantiated.
    Geometry() = delete;


    // Returns length * width.
    // Throws std::invalid_argument if any argument is negative or not finite.
    static double calculateArea(double length,
                                double width);


    // Returns length * width * height.
    // Throws std::invalid_argument if any argument is negative or not finite.
    static double calculateVolume(double length,
                                  double width,
                                  double height);
};





