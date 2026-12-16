// =============================================================================
// main.cpp  -  CADApp.exe
//
// Demonstrates the three ways CADApp.exe consumes code:
//
//   Module    How it is consumed                   Needed at runtime?
//   --------  -----------------------------------  -------------------------
//   Geometry  STATIC linking   (Geometry.lib)      No - code is inside EXE
//   PMI       IMPLICIT DLL     (PMI.lib -> PMI.dll) Yes - loaded at startup
//   Export    EXPLICIT DLL     (LoadLibraryW)      Optional - loaded on demand
//
// Usage:
//   CADApp.exe [outputBaseName]
//     outputBaseName  Base path for exported files (default: "CADModel")
//                     -> <outputBaseName>.jt and <outputBaseName>.stp
//   CADApp.exe --help
// =============================================================================


#include "Geometry.h" // static library  -> resolved from Geometry.lib
#include "PMI.h"      // implicit DLL    -> resolved via import lib PMI.lib
#include "Export.h"   // explicit DLL    -> used ONLY for compile-time type
                      //                    checks; nothing is linked from it


// Keep <Windows.h> lean and stop it from defining min/max macros.
#ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
    #define NOMINMAX
#endif
#include <Windows.h>


#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <system_error>
#include <type_traits>


namespace
{
    // -------------------------------------------------------------------------
    // Constants
    // -------------------------------------------------------------------------
    constexpr const wchar_t* kPmiDllName    = L"PMI.dll";
    constexpr const wchar_t* kExportDllName = L"Export.dll";
    constexpr const char*    kDefaultOutput = "CADModel";


    // -------------------------------------------------------------------------
    // Function-pointer type for the plugin's C interface.
    //
    // static_assert keeps this type in sync with the declarations in Export.h.
    // decltype() is an unevaluated context, so it does NOT create a reference
    // to __imp_exportJT; CADApp.exe still has no link-time dependency on
    // Export.lib / Export.dll.
    // -------------------------------------------------------------------------
    using ExportFunction = bool (*)(const char*);


    static_assert(std::is_same_v<ExportFunction, decltype(&exportJT)>,
                  "ExportFunction does not match exportJT in Export.h");
    static_assert(std::is_same_v<ExportFunction, decltype(&exportSTEP)>,
                  "ExportFunction does not match exportSTEP in Export.h");


    // -------------------------------------------------------------------------
    // RAII owner for an HMODULE: FreeLibrary() is called automatically, even
    // when an exception is thrown. HMODULE is a pointer type (HINSTANCE__*),
    // so std::unique_ptr with a custom deleter fits naturally.
    // -------------------------------------------------------------------------
    struct ModuleDeleter
    {
        void operator()(HMODULE module) const noexcept
        {
            if (module != nullptr)
            {
                // Decrements the module reference count; Windows unloads the
                // DLL when the count reaches zero.
                ::FreeLibrary(module);
            }
        }
    };
    using UniqueModule = std::unique_ptr<std::remove_pointer_t<HMODULE>, ModuleDeleter>;


    // Converts a Win32 error code into readable text.
    std::string win32ErrorMessage(DWORD errorCode)
    {
        return std::system_category().message(static_cast<int>(errorCode)) +
               " (Win32 error " + std::to_string(errorCode) + ")";
    }


    // True if the named DLL is currently mapped into this process.
    // GetModuleHandleW() does NOT load anything and does NOT add a reference.
    bool isModuleLoaded(const wchar_t* dllName) noexcept
    {
        return ::GetModuleHandleW(dllName) != nullptr;
    }


    // Directory that contains CADApp.exe. Plugins are loaded from here using
    // an absolute path so the DLL search order cannot be hijacked by a
    // same-named DLL in the current working directory.
    std::filesystem::path executableDirectory()
    {
        std::wstring buffer(MAX_PATH, L'\0');


        for (;;)
        {
            const DWORD length = ::GetModuleFileNameW(
                nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));


            if (length == 0)
            {
                throw std::runtime_error("GetModuleFileNameW failed: " +
                                         win32ErrorMessage(::GetLastError()));
            }


            if (length < buffer.size())
            {
                buffer.resize(length);
                return std::filesystem::path(buffer).parent_path();
            }


            // Path was truncated (long-path systems): grow buffer and retry.
            buffer.resize(buffer.size() * 2);
        }
    }


    // -------------------------------------------------------------------------
    // ExportPlugin - wraps EXPLICIT (run-time) loading of Export.dll.
    //
    //   Step 1  LoadLibraryW()   map Export.dll into the process
    //   Step 2  GetProcAddress() look up "exportJT" / "exportSTEP"
    //   Step 3  call through a correctly typed function pointer
    //   Step 4  FreeLibrary()    done by UniqueModule's destructor
    //
    // The constructor throws std::runtime_error if the DLL or a symbol cannot
    // be found, so a constructed object is always fully usable.
    // -------------------------------------------------------------------------
    class ExportPlugin
    {
    public:
        explicit ExportPlugin(const std::filesystem::path& dllPath)
        {
            // Step 1: load the DLL.
            module_.reset(::LoadLibraryW(dllPath.c_str()));
            if (!module_)
            {
                throw std::runtime_error("LoadLibraryW(\"" + dllPath.string() +
                                         "\") failed: " +
                                         win32ErrorMessage(::GetLastError()));
            }


            // Step 2: resolve the exported (unmangled) C functions.
            exportJT_   = resolve("exportJT");
            exportSTEP_ = resolve("exportSTEP");
        }


        // Step 3: call through the function pointers.
        bool exportJT(const std::string& filePath) const
        {
            return exportJT_(filePath.c_str());
        }


        bool exportSTEP(const std::string& filePath) const
        {
            return exportSTEP_(filePath.c_str());
        }


    private:
        ExportFunction resolve(const char* symbolName) const
        {
            const FARPROC address = ::GetProcAddress(module_.get(), symbolName);
            if (address == nullptr)
            {
                throw std::runtime_error(std::string("GetProcAddress(\"") +
                                         symbolName + "\") failed: " +
                                         win32ErrorMessage(::GetLastError()));
            }


            // FARPROC is a generic function pointer; cast it to the real
            // signature. The signature MUST match the DLL's definition,
            // which the static_asserts above guarantee.
            return reinterpret_cast<ExportFunction>(address);
        }


        UniqueModule   module_;               // Step 4 happens in its dtor
        ExportFunction exportJT_   = nullptr;
        ExportFunction exportSTEP_ = nullptr;
    };


    // -------------------------------------------------------------------------
    // Console helpers
    // -------------------------------------------------------------------------
    void printHeading(const char* title)
    {
        std::cout << "\n=== " << title << " ===\n";
    }


    void printModuleState(const wchar_t* dllName, const char* displayName)
    {
        std::cout << "  " << displayName << " loaded in process : "
                  << (isModuleLoaded(dllName) ? "YES" : "no") << '\n';
    }


    void printUsage()
    {
        std::cout << "Usage: CADApp.exe [outputBaseName]\n"
                     "  outputBaseName  Base path for exported files "
                     "(default: \"" << kDefaultOutput << "\")\n"
                     "                  Produces <outputBaseName>.jt and "
                     "<outputBaseName>.stp\n";
    }


    // -------------------------------------------------------------------------
    // Scenario A: application start-up
    // -------------------------------------------------------------------------
    void scenarioStartup()
    {
        printHeading("Scenario A: Application start-up");


        // PMI.dll was mapped by the Windows loader BEFORE main() was entered,
        // because CADApp.exe's import table lists it (implicit linking).
        printModuleState(kPmiDllName, "PMI.dll   ");


        // Export.dll has NOT been loaded: CADApp.exe has no import entry for
        // it; it will only be loaded when an export is requested.
        printModuleState(kExportDllName, "Export.dll");


        std::cout << "  Geometry code is statically linked into CADApp.exe\n";
    }


    // -------------------------------------------------------------------------
    // Scenario B: geometry calculations (static library)
    // -------------------------------------------------------------------------
    void scenarioGeometry()
    {
        printHeading("Scenario B: Geometry (static library)");


        const double area   = Geometry::calculateArea(10.0, 20.0);
        const double volume = Geometry::calculateVolume(10.0, 20.0, 5.0);


        std::cout << "  Area   (10 x 20)     = " << area << " mm^2\n"
                  << "  Volume (10 x 20 x 5) = " << volume << " mm^3\n";


        // Input validation is part of the library contract.
        try
        {
            Geometry::calculateArea(-1.0, 5.0);
        }
        catch (const std::invalid_argument& e)
        {
            std::cout << "  Invalid input rejected: " << e.what() << '\n';
        }
    }


    // -------------------------------------------------------------------------
    // Scenario C: PMI operations (implicitly loaded DLL)
    // -------------------------------------------------------------------------
    void scenarioPmi()
    {
        printHeading("Scenario C: PMI (implicitly linked PMI.dll)");


        // These calls jump through CADApp.exe's import address table into
        // PMI.dll, which is already loaded.
        PMI::createDimension(25.0);
        PMI::createDimension(42.5);
        PMI::displayPMI();
        PMI::hidePMI();
    }


    // -------------------------------------------------------------------------
    // Scenario D: export (explicitly loaded DLL)
    //
    // Returns false if the export plugin is unavailable or an export failed.
    // The failure is reported, but it never terminates the application.
    // -------------------------------------------------------------------------
    bool scenarioExport(const std::string& outputBaseName)
    {
        printHeading("Scenario D: Export (explicitly loaded Export.dll)");


        printModuleState(kExportDllName, "Export.dll (before)");


        bool success = false;
        {
            // Scope limits the plugin lifetime: the DLL is unloaded at '}'.
            try
            {
                const std::filesystem::path dllPath =
                    executableDirectory() / kExportDllName;


                std::cout << "  Loading plugin: " << dllPath.string() << '\n';
                const ExportPlugin plugin(dllPath);


                printModuleState(kExportDllName, "Export.dll (loaded)");


                const bool jtOk   = plugin.exportJT(outputBaseName + ".jt");
                const bool stepOk = plugin.exportSTEP(outputBaseName + ".stp");
                success = jtOk && stepOk;
            }
            catch (const std::exception& e)
            {
                // Graceful degradation: the optional feature is unavailable,
                // but the rest of the application keeps working.
                std::cerr << "  Export functionality unavailable: "
                          << e.what() << '\n';
            }
        } // <- ExportPlugin destroyed -> FreeLibrary(Export.dll)


        printModuleState(kExportDllName, "Export.dll (after) ");
        return success;
    }
} // namespace


int main(int argc, char* argv[])
{
    try
    {
        std::string outputBaseName = kDefaultOutput;


        if (argc > 2)
        {
            printUsage();
            return EXIT_FAILURE;
        }
        if (argc == 2)
        {
            const std::string arg = argv[1];
            if (arg == "--help" || arg == "-h" || arg == "/?")
            {
                printUsage();
                return EXIT_SUCCESS;
            }
            outputBaseName = arg;
        }


        std::cout << "CADApp - MSVC build-process demonstration\n";


        scenarioStartup();
        scenarioGeometry();
        scenarioPmi();
        const bool exportOk = scenarioExport(outputBaseName);


        printHeading("Done");
        std::cout << (exportOk ? "  All scenarios completed successfully.\n"
                               : "  Completed; export was unavailable or failed.\n");


        // Exit code 0 = everything worked, 2 = core OK but export failed.
        return exportOk ? EXIT_SUCCESS : 2;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Fatal error: " << e.what() << '\n';
        return EXIT_FAILURE;
    }
    catch (...)
    {
        std::cerr << "Fatal error: unknown exception\n";
        return EXIT_FAILURE;
    }
}





