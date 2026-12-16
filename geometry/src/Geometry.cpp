// =============================================================================
// Geometry.cpp
//
// Implementation of the STATIC Geometry library.
//
//   cl /c Geometry.cpp      ->  Geometry.obj   (machine code + symbol table)
//   lib Geometry.obj        ->  Geometry.lib   (archive of .obj members)
//
// Inspect the (mangled) symbols that this translation unit DEFINES with:
//   dumpbin /symbols Geometry.cpp.obj
// =============================================================================
#include "Geometry.h"


#include <cmath>
#include <stdexcept>
#include <string>


namespace
{
    // Internal linkage (anonymous namespace): this helper never appears as an
    // external symbol in Geometry.obj, so it cannot clash with other modules.
    void requireNonNegative(double value, const char* parameterName)
    {
        if (!std::isfinite(value) || value < 0.0)
        {
            throw std::invalid_argument(
                std::string("Geometry: '") + parameterName +
                "' must be a finite, non-negative number");
        }
    }
} // namespace


double Geometry::calculateArea(double length, double width)
{
    requireNonNegative(length, "length");
    requireNonNegative(width, "width");


    return length * width;
}


double Geometry::calculateVolume(double length, double width, double height)
{
    requireNonNegative(height, "height");


    // Reuse the area calculation (also validates length and width).
    return calculateArea(length, width) * height;
}





