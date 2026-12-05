# VOX STAGE: efectos vocales rápidos (VST3 / AU)

Graba una frase de tu voz, eliges un preset y arrastras el audio procesado directo a la playlist de FL Studio.

## Presets (23)
- **Stutter y cortes:** Stutter 1/8 · Stutter 1/16 · Stutter Build (acelerado) · Gate 1/16 · Gate 1/8 · Tape Stop · Reverso
- **Risers:** Riser corto · Riser largo 1, 2 y 4 compases · Reverse Swell
- **Throws:** Reverb Throw corto y largo · Delay Throw 1/8 punteado, 1/4, 1/2 y filtrado
- **Estilo y capas:** Estilo Travis: Space · Estilo Travis: Adlib · Octava abajo (doble) · Octava arriba (doble) · Radio / Teléfono

Todos se sincronizan al BPM de tu proyecto. La perilla **Intensidad** controla cuánto efecto aplica cada preset.

**Completo / Solo efecto:** en throws, risers largos, Reverse Swell, estilo Travis y octavas puedes imprimir solo el efecto (la reverb, el delay, la capa) sin tu voz. En stutter, gate, tape stop, reverso, riser corto y radio el efecto *es* la voz transformada, así que solo existe Completo.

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

3. **Descargar y compilar.** Pega en la Terminal:
   ```
   git clone https://github.com/francocesti21/vox-stage ~/vox-stage
   cd ~/vox-stage
   cmake -B build -DCMAKE_BUILD_TYPE=Release
   cmake --build build --config Release -j8
   ```
   La primera vez descarga JUCE (el framework del plugin) y tarda varios minutos. Al terminar, el plugin se copia solo a:
   - `~/Library/Audio/Plug-Ins/VST3/VOX STAGE.vst3`
   - `~/Library/Audio/Plug-Ins/Components/VOX STAGE.component` (AU, para Logic o Ableton)

4. **FL Studio.** Ve a *Options → Manage plugins → Find installed plugins*. Busca **VOX STAGE** y márcalo con la estrella para tenerlo a mano.

## 2. Cómo se usa en FL Studio

### Armado en tu template (una sola vez)
1. Pon **VOX STAGE en el último slot de tu bus de Voces**. No cambia el sonido: solo escucha la voz ya mezclada (con tu autotune y tu cadena).
2. Crea una pista en el playlist llamada **FX Lab**, con su propio canal del mixer, también llamado **FX Lab**, enviado al bus de Voces. Ahí van los efectos impresos, sin chocar con la voz principal.

> No pongas el plugin en el canal FX Lab mandándole la voz por envío: como el plugin deja pasar el audio, la voz sonaría duplicada.

### Imprimir un efecto
1. Pon en **solo** la pista de voz que quieres capturar (por ejemplo, la principal).
2. Abre VOX STAGE desde el bus de Voces, pulsa **GRABAR** ("ESPERANDO PLAY…"), dale Play un poco antes de la frase y para cuando termine. El efecto se aplica solo al terminar.
3. **Elige la parte:** arrastra sobre la onda para seleccionar. Para corregirla, **arrastra los bordes** (inicio o fin); no hace falta marcar de nuevo. Doble clic selecciona todo. **GRILLA** ajusta la selección a semicorcheas.
4. **PRESETS** (arriba) abre la lista por categorías y después muestra el nombre del preset elegido. Ajusta **MIX** (cuánto efecto) y **LARGO** (de 50 ms a 3 s: cuánto dura el swell, el riser o la cola) y elige **COMPLETO** o **SOLO EFECTO**. Cada cambio se aplica solo.
5. **ESCUCHAR** y después **arrastra la onda de RESULTADO a la pista FX Lab**, alineada con la frase.
   - Si el preset empieza antes de la frase (Stutter, Reverse Swell), te dice cuántos tiempos antes poner el clip. La línea **FRASE** marca dónde entra.
   - Los risers largos terminan justo donde acaba el clip: haz coincidir el final con el drop.
6. **↶** (arriba) deshace el último cambio (selección, preset, perillas o modo).
7. El botón de **%** cambia el tamaño de la ventana (75, 100 o 125 %).

Al arrastrar, el resultado se guarda como WAV de 24 bits en `Música/VOX STAGE`.

## 3. Actualizar el plugin
Cuando salga una versión nueva:
```
cd ~/vox-stage && git pull && cmake --build build --config Release -j8
```
Si lo descargaste en otra carpeta, cambia `~/vox-stage` por la ruta de tu carpeta.
Después cierra y vuelve a abrir FL Studio.

## Archivos del proyecto
- `Source/Effects.cpp`: el motor de los efectos. Aquí se agregan presets nuevos (lista `getPresets()`).
- `Source/PluginProcessor.cpp`: graba el audio que pasa por el plugin.
- `Source/PluginEditor.cpp`: la interfaz (colores en `PluginEditor.h`, sección `colours`).
- `Tests/RenderTest.cpp`: prueba que aplica todos los presets a una voz de prueba.
