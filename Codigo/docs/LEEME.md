# AzA-STUTTER 1.0.0 · Vocal Stutter Effect (AZA)

## Instalar (Windows 10/11, 64 bits)
1. Cierra Cubase / Fender Studio Pro.
2. Copia la carpeta completa `AzA-STUTTER.vst3` (de `VST3-Windows/`) a `C:\Program Files\Common Files\VST3\`.
3. Abre el DAW:
   - **Cubase:** Studio > VST Plug-in Manager > volver a escanear. Aparece como AzA-STUTTER (AZA).
   - **Fender Studio Pro:** vuelve a buscar plugins en las opciones de Plug-Ins y reinicia.
4. Insértalo en la pista de voz y dale Play (la rejilla sigue el BPM y la posición del proyecto).

No necesita instalar nada más.

## Uso
| Control | Qué hace |
|---|---|
| Stutter Speed | 1/1 a 1/32T (D = con puntillo, T = tresillo) y patrones Dembow, Trap Roll, Acelerar |
| Gate Time | Cuánto suena cada corte (100 % = sin silencios) |
| Pitch Shift | -24 a +24 semitonos sobre la señal procesada |
| Mix | 0 % voz original, 100 % procesada |
| Output | -24 a +24 dB con protección: el pico nunca pasa de -0.1 dBFS |
| STUTTER ON/OFF | Activa la repetición. Los efectos encendidos siguen sonando con el stutter apagado |
| Engranaje | Repeticiones, reverse, tono por repetición, modo Pitch FX, filtro, drive, delay, reverb, chorus, activación por MIDI |
| Menú | Guardar/eliminar presets propios, abrir su carpeta, tamaño de ventana |

- Perillas: arrastra arriba/abajo, doble clic en la perilla restaura, doble clic en el valor permite escribirlo.
- El stutter repite lo que acaba de sonar: la primera vuelta de cada ciclo es tu voz en directo (también en Reverse).
- **Modo MIDI:** activa "Activar con nota MIDI" y envía notas al plugin desde una pista MIDI; repite solo mientras la nota está pulsada.
- El pitch shifter es granular: añade unos 20 ms a la señal procesada cuando el tono no es 0. En saltos grandes suena "robótico".
- Presets propios: `%APPDATA%\AZA\AzA-STUTTER\Presets`.

## Compilar en Visual Studio 2022
Instala Visual Studio 2022 (carga "Desarrollo para el escritorio con C++", incluye CMake) y Git.

**Opción A, CMake (recomendada).** En "x64 Native Tools Command Prompt", dentro de la carpeta `Codigo`:

    cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DAZA_TESTS=ON
    cmake --build build --config Release
    build\tests\AzaTests_artefacts\Release\AzaTests.exe

JUCE 8.0.4 se descarga solo. El resultado queda en `build\AzaStutter_artefacts\Release\VST3\`.

**Opción B, Projucer.** Descarga JUCE 8.0.4, abre `AzA-STUTTER.jucer`, coloca JUCE junto a la carpeta `Codigo` (ruta `../JUCE/modules`) o cambia la ruta de módulos, pulsa "Save and Open in IDE" y compila en Release x64.

**Opción C, GitHub Actions.** Sube el contenido de `Codigo` a un repositorio: `.github/workflows/windows.yml` compila con Visual Studio y deja el VST3 para descargar.

## Organización del código
| Carpeta / archivo | Contenido |
|---|---|
| `Source/dsp/` | Motor de stutter, pitch shifter, cadena de efectos |
| `Source/ui/` | Interfaz (lienzo, perillas, botones, lista, configuración) |
| `Source/presets/` | 18 presets de fábrica y presets del usuario |
| `Source/host/` | Sincronía con el DAW y MIDI |
| `Source/Parameters.*` | Parámetros automatizables |
| `Source/PluginProcessor.*` | Unión de todo y protección de salida |
| `assets/`, `tools/` | Imágenes generadas desde la referencia y el script que las crea |
| `tests/` | Pruebas automáticas |
| `cmake/` | Solo para la compilación cruzada desde Linux |

## Antes de venderlo
- JUCE es AGPLv3 o licencia propia. Su plan Starter (gratuito) permite vender software cerrado hasta 20 000 USD al año; confirma las condiciones vigentes en https://juce.com/get-juce/
- El binario incluido se compiló con llvm-mingw, que JUCE no soporta oficialmente. Para la versión comercial compila con Visual Studio y firma el ejecutable.
- La fuente incluida (Liberation Sans) es de licencia SIL OFL 1.1.
