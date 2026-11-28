# VelvetCube by Vidal

Quinto y ultimo plugin de la **Velvet Suite by Vidal**: delay vintage de cinta con modulacion calida.
VST3 para Windows (probado en el flujo de trabajo con REAPER). JUCE 8 + CMake + GitHub Actions.

## Estructura

```
CMakeLists.txt
.github/workflows/build.yml
Source/
  PluginProcessor.h / .cpp   (DSP + parametros + estado)
  PluginEditor.h / .cpp      (GUI Velvet, 820 x 500 px)
  VelvetCubePresets.h        (5 presets + tabla de notas SYNC)
```

## Compilar con GitHub Actions

1. Sube el contenido de esta carpeta a la raiz del repositorio (rama `main` o `master`).
2. El workflow `Build VelvetCube VST3` se ejecuta solo en cada push (o a mano con *Run workflow*).
3. Descarga el artefacto `VelvetCube-VST3-Windows`: contiene `VelvetCube by Vidal.vst3`.
4. Copia el `.vst3` a `C:\Program Files\Common Files\VST3\` y reescanea plugins en REAPER.

## Controles

| Control | Rango | Descripcion |
|---|---|---|
| Time | 5 - 1000 ms (log) | Retardo. Con SYNC pasa a notas 1/32 ... 1/1 (con puntillos) segun el tempo del host |
| Feedback | 0 - 100 % | Repeticiones. Por encima de ~97 % entra en oscilacion controlada (saturacion en el bucle) |
| Mix | 0 - 100 % | Dry/Wet de potencia constante |
| Tape Age | 0 - 100 % | Perdida de agudos, compresion y saturacion armonica de cinta |
| Wow & Flutter | 0 - 100 % | Inestabilidad de tono lenta + rapida, descorrelada entre L y R |
| Low Cut | 20 - 1000 Hz | Filtro paso alto dentro del bucle de feedback |
| High Cut | 1 - 20 kHz | Filtro paso bajo (2 polos) dentro del bucle de feedback |
| SYNC / PING PONG / LO-FI / BYPASS | on/off | Tempo del host, repeticiones cruzadas L/R, reduccion de ancho de banda y resolucion, bypass con crossfade |

Doble clic en una perilla la restablece; doble clic en su valor permite escribirlo.
El preset elegido se guarda en el estado del proyecto.

## Notas de diseno

- Estereo estricto (2 entradas / 2 salidas).
- Cambiar Time con la rueda produce el pitch-bend tipico de una cinta (el tiempo se suaviza ~100 ms).
- Interpolacion Hermite de 4 puntos en la linea de retardo.
- Retardo maximo 2 s; con SYNC y tempos muy lentos se limita a 2 s.
- Sin reportar latencia (el efecto no introduce latencia en la senal seca).
- Cola reportada al host: 8 s.
