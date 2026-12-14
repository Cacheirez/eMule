# Prueba del 14-12-2026: vigilancia terminada antes de recoger la pausa

## Resultado observado

Se ha localizado una única sesión del observador, iniciada el 14-12-2026 a las
16:31:27 Europe/Madrid. Identidad: cliente Tamaño `3024ad1` correcto en la carpeta
portable de prueba K:. No se ha arrancado eMule ni escrito en K: durante el análisis.

El historial GUI solo cubre **2,658 segundos**: cinco respuestas, armado después de
las primeras tres y una sexta muestra con error 1400 (ventana ya inexistente).
El resultado termina con `target_window_closed`: cero timeouts, cero intentos,
cero capturas y cero errores del escritor. No hay ningún dump de esta prueba.
**No permite diagnosticar ni aceptar el bloqueo o el escalado del cliente.**

No se conserva en esta sesión identidad suficiente para demostrar qué diálogo
concreto desapareció. La causa exacta de su desaparición queda sin confirmar;
no se atribuye al disco, a DPI ni a una operación de eMule. La selección anterior
aceptaba el primer diálogo sin propietario de la clase `#32770` del PID propio,
y terminaba la vigilancia si desaparecía. Ese contrato permite confundir un
diálogo transitorio con la ventana principal y perder el resto del ensayo.

Originales y hashes conservados en privado en `evidence/hdd-capture-20261214/`.
No se publican rutas personales, historial bruto, capturas ni datos de descargas.
Miguel confirma **dos pausas con recuperación automática**. Las asocia a saturarse
la bajada; inmediatamente después observa velocidad 0 en todos los archivos.
Es una observación del ensayo, no una medición de colas/disco. Como la vigilancia
terminó a los 2,658 s, no puede correlacionarse todavía con el hilo GUI, admisión,
colas IOCP/payload, escrituras o temporizadores. No se convierte en causalidad.

## Corrección acotada del observador

- La ventana debe pertenecer al mismo proceso creado por el observador, no tener
  propietario y usar la clase esperada. Además exige barra de estado de clase
  `msctls_statusbar32` con ID 100 y toolbar de clase `ToolbarWindow32` con ID 16127.
  Esos marcadores se verifican en `resource.h`, `MuleToolBarCtrl.h`, `emule.rc` y
  la creación de controles en `CemuleDlg::OnInitDialog` del cliente fijado.
- La toolbar puede estar dentro de un rebar: se buscan descendientes, sin depender
  de texto/título, idioma, tamaño, escalado o visibilidad de la ventana.
- Si desaparece la ventana, registra `window_lost`, desarma y vuelve a buscar
  dentro del mismo PID durante un máximo de 180 s. Al seleccionar otra ventana
  registra `window_selected` y exige tres respuestas nuevas antes de capturar.
  No se conecta a otros procesos ni reinicia eMule.
- El fin real del proceso o la petición del usuario siguen deteniendo la vigilancia.
  La ventana del observador muestra el motivo cuando termina. El botón de finalizar
  conserva el orden: detener vigilancia, solicitar cierre normal, dejar drenar.
- Cotas de archivos, espacio NVMe, memoria, escritor aislado y límites por sesión
  permanecen vigentes. El EXE/PDB del cliente y sus formatos/errores/cierre no cambian.

## Validación y entrega

Compilación x64 `/W4 /WX` y diez escenarios sintéticos: **PASS local**.
Se conservan los ocho controles anteriores y se añaden:

1. Diálogo transitorio de la misma clase y sin marcadores, situado delante de la
   ventana principal: nunca se selecciona; tras su cierre se captura la pausa del
   hilo GUI verdadero. La toolbar del fixture está anidada como en un rebar.
2. Ventana principal destruida y recreada mientras el proceso sigue vivo:
   `window_lost`, nuevo HWND seleccionado, nuevo armado y captura posterior,
   hasta finalización normal del fixture.

Dumps verificados por streams/PID; historial, rotación, cotas, fallback y cierre
siguen pasando. Evidencia local `evidence/build/hang-capture-main-window-v1/`.
[CI independiente 49326966116](https://github.com/Cacheirez/eMule/actions/runs/49326966116): **PASS**, fuente `02770d8`.
CDB resuelve `fixtureProc` dentro de `SleepEx` en el dump de la ventana recreada.
Paquete actual y hashes en `BUILD_ARTIFACTS.md`. Fuente de entrega `b4c0a6a`,
con el mismo código nativo cualificado; solo amplía documentación/empaquetado.

Se prepara actualización pequeña que sustituye únicamente observador/lanzadores,
documentación y sus fuentes GPL en la carpeta actual de prueba. **No incluye
emule.exe, configuración, Temp ni Incoming**, para conservar las descargas del
ensayo. También se conserva un paquete completo independiente.

**Siguiente paso:** reproducir de nuevo con la vigilancia corregida y revisar la
sesión resultante. Se requiere la intervención de Miguel para la prueba real;
no otra cuenta ni un dump manual. La congelación sigue sin causa demostrada.
