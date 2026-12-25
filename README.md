# VolumenSeguro · Windows x64

[Español](#español) · [English](#english)

![Icono de VolumenSeguro](icono.png)

Descarga / Download: [VolumenSeguro_Windows_x64.zip](https://github.com/desechohDesHumumano25-code/VolumenSeguro/raw/refs/heads/main/VolumenSeguro_Windows_x64.zip)

De prueba / Test build: [VolumenSeguro_Windows_x64_Prueba.zip](https://github.com/desechohDesHumumano25-code/VolumenSeguro/raw/refs/heads/main/VolumenSeguro_Windows_x64_Prueba.zip)

- **Español:** la versión de prueba agrega inglés, modo día y ajuste a la escala de Windows, y vuelve a 0 dB si el programa se cierra de golpe. Se probó con una carpeta simulada, no con Equalizer APO real.
- **English:** the test build adds English, day mode and Windows display scaling, and returns to 0 dB if the program crashes. It was checked with a simulated folder, not with real Equalizer APO.

## Español

**Utilidad para Windows con Equalizer APO.** Una ventana pequeña para añadir de 0 a +6 dB de refuerzo al audio de todas las aplicaciones que reproducen por la salida configurada. No mueve el volumen de Windows, no analiza pisadas, no instala controladores y no solicita administrador en el uso normal. Requiere [Equalizer APO](https://sourceforge.net/projects/equalizerapo/) instalado por separado. Los ejecutables no están firmados.

**El semáforo es orientativo, no una protección auditiva.** Mide solo la ganancia que se añade: 0 dB sin refuerzo, hasta +2 verde, hasta +4 amarillo (precaución) y por encima de +4 rojo (refuerzo alto). Los umbrales son decisiones de interfaz, no límites médicos. El riesgo real depende del dispositivo, sensibilidad y ajuste de auriculares o altavoces, nivel de la fuente, volumen de salida y tiempo de exposición. Incluso en verde puede sonar demasiado fuerte. El piloto no lleva limitador; un refuerzo puede producir saturación digital.

### Conexión y prueba privada
1. Cierra otras versiones de VolumenSeguro. Extrae el ZIP. Debes tener Equalizer APO instalado y activo en la salida de **reproducción** que quieras usar.
2. Ejecuta **Conectar APO.exe** una vez y, autoriza el aviso de Windows solo para la instalación predeterminada. Si APO está en una carpeta personalizada, el conector usa la ruta registrada por APO y no solicita permisos elevados: debe poder escribir allí con tu cuenta. No instala APO ni cambia la selección de dispositivos. Añade un bloque identificado al final de `config.txt`, guarda un respaldo y da acceso de escritura solo a tu cuenta en la nueva subcarpeta VolumenSeguro. Este conector no usa PowerShell. Si no se puede ejecutar o falla, no desactives políticas: usa los pasos manuales de abajo.
3. Cuando termine bien, la pantalla destacará **VolumenSeguro.exe** en color. Solo el conector irá a la papelera; si Windows no permite reciclarlo, se conserva. De ahí en más abre **solo VolumenSeguro.exe**, sin volver a conectar ni pedir permisos en cada arranque. Con escucha baja, mueve la barra a **+1 dB**. La barra actualiza la ganancia al arrastrar, sin botón de aplicar. «Archivo guardado» no garantiza que APO lo haya leído. Comprueba que se oiga el cambio y que **Volver a 0 dB** lo quite. La X intenta volver a cero y cierra siempre. Si falla la escritura, el refuerzo anterior puede seguir activo. En la versión de prueba, los botones **Día/Noche** y **EN/ES** cambian el modo y el idioma. La primera vez usa el idioma de Windows y el modo noche; después recuerda lo que elijas en el registro de tu usuario (`HKCU\Software\VolumenSeguro`).
4. Si no hay cambio, abre **Device Selector / Configurator** de Equalizer APO y verifica la salida que realmente usas. Este refuerzo se aplica después de mezclar la salida; no actúa en el micrófono ni en salidas sin APO en esa etapa. Si el editor de APO no lee el Include, no des por validada la prueba.

**Alternativa manual:** dentro de la carpeta de configuración activa de APO, crea una subcarpeta `VolumenSeguro`, coloca dentro el archivo `Manual/VolumenSeguro.gain.txt` del ZIP a cero y asegúrate de que tu cuenta puede escribir ahí, sin que la aplicación deba elevarse. Al final de `config.txt`, en el editor de APO, añade:

```text
# BEGIN VOLUMENSEGURO
Device: all
Stage: post-mix
Channel: all
Include: VolumenSeguro\VolumenSeguro.gain.txt
# END VOLUMENSEGURO
```

**Retirar:** vuelve a 0 dB y quita solo ese bloque en el editor. El respaldo sirve únicamente si quieres recuperar el perfil anterior completo, descartando cambios posteriores. La app no reescribe el perfil ni administra permisos.

### Estado y compilación
**Versión principal:** pruebas del formato y del rango ejecutadas en Linux. Una versión anterior con esta misma conexión fue probada en Windows; esta no se ejecutó de nuevo.

**Versión de prueba:** la ventana se probó en Windows con una carpeta simulada: cierre normal, cierre de golpe y reapertura. El conector compila, pero no se ejecutó. Mientras hay refuerzo queda un segundo proceso de unos 6 MB que lo devuelve a 0. No protege ante un apagado brusco del PC: en ese caso vuelve a 0 al abrir el programa.

La carpeta [`fuentes`](fuentes) tiene el código de la versión de prueba, compilada con Visual Studio (MSVC). La principal se compiló con Zig 0.15.2; su código está dentro de su ZIP. Con Zig, desde `fuentes` (sin repetir con la versión de prueba):
```sh
python3 assets/make_res.py
zig cc -target x86_64-windows-gnu -std=c11 -O2 -Wall -Wextra -Werror \
  -municode -Wl,--subsystem,windows ui.c boost.c fin.c VolumenSeguro.res -lcomctl32 -lgdi32 -ldwmapi -ladvapi32 -lole32 -luuid -lshell32 -o VolumenSeguro.exe
zig cc -target x86_64-windows-gnu -std=c11 -O2 -Wall -Wextra -Werror \
  -municode -Wl,--subsystem,windows conectar.c -ladvapi32 -lshell32 -o "Conectar APO.exe"
cc -std=c11 -Wall -Wextra -Werror tests.c -o tests && ./tests
```

## English

**Windows utility for Equalizer APO.** One small window adds 0 to +6 dB of gain to all apps playing through the configured output device. No Windows volume changes, footstep detection, drivers or admin requests during normal use. Install [Equalizer APO](https://sourceforge.net/projects/equalizerapo/) separately. The executables are unsigned.

**The traffic-light indicator is advisory, not hearing protection.** It shows added gain only: off at 0 dB, green up to +2, yellow up to +4 and red above +4. These are interface thresholds, not medical limits. Actual risk depends on device, headphone or speaker sensitivity and fit, source and output levels, and duration. Green does not mean safe. The pilot has no limiter and can cause digital clipping.

Extract the ZIP and close earlier copies. Run **Conectar APO.exe** once if Equalizer APO is installed and active on the playback device. Windows asks for admin approval only for the default installation. For a custom installation, the connector uses APO’s registered path and your normal account must already have write access there. It appends the documented block, backs up the existing profile and grants the current account write access only to its dedicated config subfolder. The connector does not use PowerShell. On success the finish screen highlights **VolumenSeguro.exe** and sends only the connector to the Recycle Bin. If recycling is unavailable, the connector stays in place. Open only **VolumenSeguro.exe** from then on; it runs without admin rights and does not reconnect at startup. Do not bypass security policy if setup is blocked; the manual block and path are shown above.

At low listening volume, drag to +1 dB, check that it changes the sound, then reset to 0 dB. The slider updates gain while you drag it; no Apply button is needed. Closing always exits and attempts to reset to 0 dB. A failed write may leave the previous boost active. In the test build, the **Day/Night** and **EN/ES** buttons change the mode and language. The first run follows the Windows language and night mode; after that your choice is kept in your user registry (`HKCU\Software\VolumenSeguro`). To remove it, reset to 0 dB and remove just the identified block. The app checks only the configuration file, not the sound. **Main download:** a previous build with the same Equalizer APO connection was tested on Windows; this one was not rerun. **Test build:** its window was tested on Windows with a simulated folder; the connector compiles but was not run. While a boost is active, a second process of about 6 MB waits to reset it. It cannot act on a sudden power loss; in that case the boost resets when you next open the program. The [`fuentes`](fuentes) folder holds the test build's source, compiled with Visual Studio (MSVC).

[Equalizer APO configuration reference](https://sourceforge.net/p/equalizerapo/wiki/Configuration%20reference/) · [WHO safe listening guidance](https://www.who.int/news-room/questions-and-answers/item/deafness-and-hearing-loss-safe-listening)

## Licencia / License

[PolyForm Noncommercial 1.0.0](LICENSE). Puedes usar, modificar y compartir VolumenSeguro sin fines comerciales, conservando la línea `Required Notice` que nombra a Sax.

You may use, change and share VolumenSeguro for noncommercial purposes, keeping the `Required Notice` line that credits Sax.
