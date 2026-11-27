# VOX FX 21: efectos vocales rápidos (VST3 / AU)

Graba una frase de tu voz, eliges un preset y arrastras el audio procesado directo a la playlist de FL Studio.

## Presets
Stutter 1/8 · Stutter 1/16 · Stutter Build (acelerado) · Riser suave · Riser al drop · Reverse Swell · Reverso · Tape Stop · Gate 1/16 · Gate 1/8 · Echo Throw 1/8 punteado · Echo Throw 1/4 · Radio / Teléfono

Todos se sincronizan al BPM de tu proyecto. La perilla **Intensidad** controla cuánto efecto aplica cada preset.

---

## 1. Compilarlo en tu Mac (solo la primera vez, unos 15 minutos)

1. **Herramientas de Apple.** Abre la app Terminal y pega:
   ```
   xcode-select --install
   ```
   Acepta la ventana que aparece. Si ya tienes Xcode instalado, sáltate este paso.

2. **CMake.** Si no tienes Homebrew, instálalo desde https://brew.sh. Después:
   ```
   brew install cmake
   ```

3. **Compilar.** Descomprime la carpeta `VOXFX21` en Documentos y pega en la Terminal:
   ```
   cd ~/Documents/VOXFX21
   cmake -B build -DCMAKE_BUILD_TYPE=Release
   cmake --build build --config Release -j8
   ```
   La primera vez descarga JUCE (el framework del plugin) y tarda varios minutos. Al terminar, el plugin se copia solo a:
   - `~/Library/Audio/Plug-Ins/VST3/VOX FX 21.vst3`
   - `~/Library/Audio/Plug-Ins/Components/VOX FX 21.component` (AU, para Logic o Ableton)

4. **FL Studio.** Ve a *Options → Manage plugins → Find installed plugins*. Busca **VOX FX 21** y márcalo con la estrella para tenerlo a mano.

## 2. Cómo se usa en FL Studio

1. Pon **VOX FX 21** en un slot del mixer de tu pista de voz. El plugin no cambia el sonido de la pista: solo escucha.
2. Pulsa **GRABAR** (dice "ESPERANDO PLAY…"), pon el cursor un poco antes de la frase y dale Play. Para cuando termine. La onda aparece en la pantalla.
   - También puedes **soltar un WAV** sobre el plugin, por ejemplo desde el navegador de FL.
3. **Arrastra sobre la onda** para elegir la frase o la palabra. Doble clic selecciona todo. Si activas *Ajustar a la grilla*, la selección cae en semicorcheas.
4. Elige el preset con **< >**, ajusta la **Intensidad** y pulsa **APLICAR EFECTO**.
5. Pulsa **ESCUCHAR** para oír el resultado. Después **arrastra la onda de RESULTADO a la playlist**.
   - Si el preset empieza antes que la frase (Stutter, Reverse Swell), te dice cuántos tiempos antes poner el clip. La línea **FRASE** marca dónde entra.
   - Cada resultado se guarda como WAV de 24 bits en `Música/VOX FX 21`. El botón **CARPETA** la abre por si el arrastre falla.

**Tip:** pon el efecto en una pista aparte y deja la voz original sin tocar. Así combinas, por ejemplo, la frase limpia con un Echo Throw en la última palabra.

## Archivos del proyecto
- `Source/Effects.cpp`: el motor de los efectos. Aquí se agregan presets nuevos (lista `getPresets()`).
- `Source/PluginProcessor.cpp`: graba el audio que pasa por el plugin.
- `Source/PluginEditor.cpp`: la interfaz (colores en `PluginEditor.h`, sección `colours`).
- `Tests/RenderTest.cpp`: prueba que aplica todos los presets a una voz de prueba.
