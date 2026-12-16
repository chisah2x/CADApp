// =============================================================================
// Export.cpp
//
// Implementation of the optional Export plugin (explicitly loaded DLL).
//
// Compiled with EXPORT_BUILD defined, so EXPORT_API == __declspec(dllexport).
// Because the functions are extern "C", the export table contains the
// undecorated names "exportJT" and "exportSTEP":
//   dumpbin /exports Export.dll
//
// The file contents written here are illustrative placeholders: a real JT
// writer would emit the binary JT format, and a real STEP writer would emit
// geometry entities in the DATA section.
// =============================================================================
#include "Export.h"


#include <exception>
#include <fstream>
#include <iostream>
#include <string>


namespace
{
    // Writes 'content' to 'filePath'. Never throws.
    bool writeTextFile(const char* filePath,
                       const char* formatName,
                       const std::string& content) noexcept
    {
        try
        {
            if (filePath == nullptr || *filePath == '\0')
            {
                std::cerr << "  [Export.dll] " << formatName
                          << " export failed: empty file path\n";
                return false;
            }


            std::ofstream out(filePath, std::ios::binary | std::ios::trunc);
            if (!out)
            {
                std::cerr << "  [Export.dll] " << formatName
                          << " export failed: cannot open '" << filePath << "'\n";
                return false;
            }


            out << content;
            out.flush();
            if (!out)
            {
                std::cerr << "  [Export.dll] " << formatName
                          << " export failed: write error on '" << filePath << "'\n";
                return false;
            }


            std::cout << "  [Export.dll] " << formatName
                      << " file written: " << filePath << '\n';
            return true;
        }
        catch (const std::exception& e)
        {
            // Never let an exception escape through the C interface.
            std::cerr << "  [Export.dll] " << formatName
                      << " export failed: " << e.what() << '\n';
            return false;
        }
        catch (...)
        {
            return false;
        }
    }
} // namespace


extern "C"
{
    EXPORT_API bool exportJT(const char* filePath)
    {
        // Placeholder content (real JT files are binary).
        const std::string content =
            "JT-PLACEHOLDER\n"
            "Generator: CADApp Export plugin\n"
            "Note: illustrative output, not a valid JT file.\n";


        return writeTextFile(filePath, "JT", content);
    }


    EXPORT_API bool exportSTEP(const char* filePath)
    {
        // Minimal ISO 10303-21 skeleton (header only, empty DATA section).
        const std::string content =
            "ISO-10303-21;\n"
            "HEADER;\n"
            "FILE_DESCRIPTION(('CADApp illustrative export'),'2;1');\n"
            "FILE_NAME('model','',(''),(''),'CADApp','CADApp Export plugin','');\n"
            "FILE_SCHEMA(('AP242_MANAGED_MODEL_BASED_3D_ENGINEERING_MIM_LF'));\n"
            "ENDSEC;\n"
            "DATA;\n"
            "ENDSEC;\n"
            "END-ISO-10303-21;\n";


        return writeTextFile(filePath, "STEP", content);
    }
}





