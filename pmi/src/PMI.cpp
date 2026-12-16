// =============================================================================
// PMI.cpp
//
// Implementation of the DYNAMIC PMI library (implicitly loaded).
//
// Compiled with PMI_BUILD defined, so PMI_API == __declspec(dllexport).
//
//   cl /c /DPMI_BUILD PMI.cpp   ->  PMI.obj
//   link /DLL PMI.obj           ->  PMI.dll  (code + export table)
//                                   PMI.lib  (import library for consumers)
//                                   PMI.exp  (intermediate export file)
//                                   PMI.pdb  (debug symbols, Debug builds)
//
// Inspect the export table with:
//   dumpbin /exports PMI.dll
// =============================================================================
#include "PMI.h"


#include <cmath>
#include <cstddef>
#include <iostream>
#include <mutex>
#include <stdexcept>
#include <vector>


namespace
{
    // All module state lives inside the DLL and is hidden from consumers.
    struct PMIState
    {
        std::mutex          mutex;
        std::vector<double> dimensions;
        bool                visible = true;
    };


    // Function-local static ("Meyers singleton"):
    //  * initialisation is thread-safe (C++11 "magic statics"),
    //  * avoids static-initialisation-order problems,
    //  * no heavy work is done inside DllMain / under the loader lock.
    PMIState& state()
    {
        static PMIState instance;
        return instance;
    }
} // namespace


void PMI::createDimension(double value)
{
    if (!std::isfinite(value) || value <= 0.0)
    {
        throw std::invalid_argument(
            "PMI::createDimension: value must be a positive, finite number");
    }


    PMIState& s = state();
    const std::lock_guard<std::mutex> lock(s.mutex);


    s.dimensions.push_back(value);
    std::cout << "  [PMI.dll] Created dimension #" << s.dimensions.size()
              << " = " << value << " mm\n";
}


void PMI::displayPMI()
{
    PMIState& s = state();
    const std::lock_guard<std::mutex> lock(s.mutex);


    s.visible = true;
    std::cout << "  [PMI.dll] Displaying " << s.dimensions.size()
              << " PMI annotation(s):\n";


    for (std::size_t i = 0; i < s.dimensions.size(); ++i)
    {
        std::cout << "              D" << (i + 1) << " : "
                  << s.dimensions[i] << " mm\n";
    }
}


void PMI::hidePMI()
{
    PMIState& s = state();
    const std::lock_guard<std::mutex> lock(s.mutex);


    s.visible = false;
    std::cout << "  [PMI.dll] PMI annotations hidden\n";
}





