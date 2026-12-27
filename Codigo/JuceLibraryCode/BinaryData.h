/* =========================================================================================

   This is an auto-generated file: Any edits you make may be overwritten!

*/

#pragma once

namespace BinaryData
{
    extern const char*   LiberationSansBold_ttf;
    const int            LiberationSansBold_ttfSize = 414568;

    extern const char*   LiberationSansRegular_ttf;
    const int            LiberationSansRegular_ttfSize = 410820;

    extern const char*   boton_off_png;
    const int            boton_off_pngSize = 22743;

    extern const char*   boton_on_png;
    const int            boton_on_pngSize = 65071;

    extern const char*   onda_der_png;
    const int            onda_der_pngSize = 16241;

    extern const char*   onda_izq_png;
    const int            onda_izq_pngSize = 16160;

    extern const char*   panel_png;
    const int            panel_pngSize = 1338247;

    // Number of elements in the namedResourceList and originalFileNames arrays.
    const int namedResourceListSize = 7;

    // Points to the start of a list of resource names.
    extern const char* namedResourceList[];

    // Points to the start of a list of resource filenames.
    extern const char* originalFilenames[];

    // If you provide the name of one of the binary resource variables above, this function will
    // return the corresponding data and its size (or a null pointer if the name isn't found).
    const char* getNamedResource (const char* resourceNameUTF8, int& dataSizeInBytes);

    // If you provide the name of one of the binary resource variables above, this function will
    // return the corresponding original, non-mangled filename (or a null pointer if the name isn't found).
    const char* getNamedResourceOriginalFilename (const char* resourceNameUTF8);
}
