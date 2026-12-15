# Captura automática de pausas y historial GUI independiente

## Alcance e instrucciones vigentes

Cliente `a4e1fae` (Preferencias y partes en segundo plano), con EXE/PDB y
pruebas integrales cualificados en CI 49568250328. Conserva formatos, identidad,
MD4/AICH/ICH, recuperación, errores y cierre seguro. El observador se vincula al
SHA-256 exacto de este cliente y mantiene selección/recuperación de ventana,
historial independiente y cuotas. Reserva la segunda captura para otra pausa
tras tres respuestas correctas, en lugar de consumir ambas en un único episodio.
**No se ha aceptado aún la reproducción en HDD ni el escalado.**

1. Cerrar cualquier eMule y extraer **eMule-Prueba-Preferencias** en `K:\`.
2. Abrir **INICIAR_CAPTURA.cmd**, conectar y probar descargas nuevas como antes.
3. Al acabar, usar **Finalizar prueba y cerrar eMule** en el observador y confirmar
   el cierre normal. Esperar al drenaje de trabajos pendientes.

**Ver capturas en C:** abre `%LOCALAPPDATA%\eMule-HangCapture` en el NVMe.
No hace falta otra cuenta ni un dump manual. No hay envío automático de datos.
Temp e Incoming están junto al EXE dentro de la carpeta nueva de K:; la preparación
del paquete no escribe en K: ni importa descargas/configuración privadas.
Cerrar únicamente el observador deja eMule funcionando sin vigilancia.

## Contrato del observador

- Comprueba el SHA-256 exacto de `emule.exe`; rechaza otra instancia y crea su propio
  proceso. Conserva su handle, PID y tiempo de creación. Selecciona solo la ventana
  principal por su statusbar ID 100 y toolbar ID 16127 (también dentro de rebar).
  No basta con encontrar cualquier diálogo del PID. Si desaparece la ventana,
  registra la pérdida y busca otra del mismo proceso hasta 180 s, con nuevo armado.
  No se conecta a un cliente existente.
- Copia el observador a C: antes de vigilar. C: se ha identificado localmente como
  NVMe; en ejecución exige unidad fija C: y rechaza componentes reparse del destino.
  Historial, instantáneas y escrituras de diagnóstico permanecen allí.
- Sondeo WM_NULL cada 500 ms después de cada respuesta; timeout de 1 s. Un hilo
  controlador detecta también un sondeo atascado en una API de ventanas (1,2 s).
  Solo arma la captura después de tres respuestas correctas. El arranque sin
  ventana se limita a 180 s y no genera dumps; las esperas iniciales se registran.
- Historial CSV separado del anillo de E/S del cliente: UTC, QPC/frecuencia, PID,
  HWND, fase, latencia, resultado/error, DPI, contexto de escalado y tamaño de
  ventana cuando responde. Dos CSV rotativos de hasta 4 MiB cada uno. La captura
  se ejecuta en otro hilo/proceso: el muestreo continúa mientras se escribe.
- Hasta dos intentos por sesión, uno por episodio. Tres respuestas consecutivas
  rearman la segunda captura; una pausa persistente consume solo una.
  Sesión máxima de ocho horas. Memoria privada del
  cliente hasta 1 GiB para admitir la instantánea; archivo de hasta 768 MiB y
  alternativa reducida de hasta 64 MiB. Cuota total de 4 GiB entre sesiones,
  reserva de 2 GiB libres en C:. No borra capturas antiguas para hacer sitio.
  Una sesión agotada conserva historial y resultados, sin un bucle de reintentos.
- El escritor recibe únicamente el handle heredado del proceso propio, comprueba
  de nuevo PID/creación y captura una instantánea PSS. MiniDumpWriteDump trabaja
  sobre esa instantánea, con callback de escritura que impone el límite antes de
  cada escritura; los archivos parciales fallidos se eliminan.
- Deadline del escritor: 20 s. Solo puede terminar su propio escritor cuando este
  ya ha confirmado que PSS terminó de capturar. Si PSS aún no ha terminado, deja
  ese único hijo acabar y deshabilita nuevas capturas. Nunca termina ni suspende
  manualmente el cliente. Detener la vigilancia tampoco fuerza el cierre de eMule.

Una instantánea no es gratuita: la captura PSS y su memoria pueden añadir coste.
Un timeout detecta falta de respuesta, no identifica por sí mismo la causa. Si el
usuario cierra directamente eMule, su drenaje podría aparecer como pausa: usar el
botón de finalizar para excluir ese intervalo. Un bloqueo anterior al armado no
produce un dump. Si se agota cuota/tiempo, empezar otra sesión solo tras revisar
la evidencia y el espacio disponible. Los dumps pueden contener información
privada; permanecen locales, sin subida automática ni incorporación a Git/CI.

## Construcción y validación reproducibles

Con Visual Studio C++ y Python ya disponibles:

```powershell
./tools/diagnostics/Test-HangCapture.ps1
```

Compila x64 con `/std:c++14 /W4 /WX /O2 /MT /Zi` y solo arranca fixtures propios,
sin arrancar eMule real ni usar K:. El verificador revisa identidad del dump y sus streams,
historial, recuperación, rotación y cotas. El flujo CI independiente publica solo
log de compilación, identidad, resumen y CSV/JSON solo de fixtures sintéticos:
**ningún binario ni dump**, también cuando falla una aserción.

Casos: respuesta continua; arranque lento; pausa real con captura; fallback ligero
tras exceder la cota; pausa persistente con exactamente una captura; cuota
insuficiente sin parciales; timeout del escritor con cliente aún vivo e historial
continuo; cierre solicitado sin captura espuria. Todos inundan un anillo sintético
de 8.192 posiciones para comprobar que la historia GUI es independiente.
Se añaden un diálogo transitorio sin marcadores y la recreación de la ventana
principal, ambos seguidos de una pausa que debe capturarse en el mismo proceso.
Un undécimo caso provoca dos pausas separadas, esperando al primer escritor y
a la recuperación; exige dos capturas con tres respuestas y rearme entre ellas.
La prueba unitaria fuerza rotaciones y una escritura que cruza el límite del dump.

La prueba sintética no reproduce el dispositivo USB, sus fallos ni la pérdida de
escalado de Miguel. No sustituye la reproducción en K:. Se reutiliza la validación
integral del cliente de [CI 48986401284](https://github.com/Cacheirez/eMule/actions/runs/48986401284),
porque el binario del cliente no cambia.

## Evidencia local y entrega

**Histórico v2:** para la corrección vigente, ver [CAPTURE_WINDOW_RECOVERY.md](CAPTURE_WINDOW_RECOVERY.md)
y [BUILD_ARTIFACTS.md](BUILD_ARTIFACTS.md). Los datos siguientes acreditan la entrega anterior.

Fuente del observador `30b6e31`; empaquetador corregido en `8db85b9` (recursos
JPEG oficiales del webserver conservados, sin admitir capturas nuevas).
El cliente conserva exactamente EXE/PDB de `3024ad1`.
Fuente de entrega `0565536`: mismo helper, contrato incluido sin la sección circular
del hash de entrega; fuente inicial y compilación del observador siguen siendo `30b6e31`.
Compilación local MSVC x64 `/W4 /WX`: **PASS**, sin advertencias.
[CI independiente 49173270749](https://github.com/Cacheirez/eMule/actions/runs/49173270749): **PASS**, misma fuente nativa `30b6e31`.
El cambio posterior `8db85b9` solo corrige el empaquetador; no cambia el helper.
[CI independiente 49173270749](https://github.com/Cacheirez/eMule/actions/runs/49173270749): **PASS**, misma fuente nativa `30b6e31`.
El cambio posterior `8db85b9` solo corrige el empaquetador; no cambia el helper.

| Caso sintético | Resultado comprobado |
| --- | --- |
| Respuesta continua | 18 muestras, cero capturas |
| Arranque lento | Dos esperas iniciales excluidas; cero capturas |
| Pausa de 4 s | Dos timeouts, un dump completo de 37.365.502 bytes |
| Cota forzada de 2 MiB | Fallback ligero válido de 744.010 bytes |
| Pausa persistente | 15 timeouts, exactamente dos dumps, sin más intentos |
| Cota forzada de 4 KiB | Dos errores controlados, ningún dump parcial retenido |
| Escritor detenido tras PSS | Deadline ejercitado; objetivo sigue vivo, historial continuo |
| Cierre solicitado con espera | Sin captura espuria, fixture termina normalmente |

Todos los fixtures terminan normalmente, con entre 33,7 y 190,5 millones de
eventos sintéticos. Rotación y rechazo antes de cruzar la cota: **PASS**.
El verificador valida streams y PID original de los dumps completos/reducidos.
CDB con PDB emparejado resuelve `fixtureProc` dentro de `SleepEx` y el hilo `flood`:
la instantánea contiene la pausa real provocada. La prueba detectó y corrigió
una carrera al destruir la ventana: error 1400 se registra como cierre, no pausa.
El primer ensayo persistente era demasiado corto para dos escritores completos;
se amplió únicamente ese fixture y se comprobó el tope real de dos capturas.

Paquete local **eMule-Prueba-HDD-Captura-v2.zip**, raíz `eMule-Prueba-Captura`,
54.318.807 bytes, SHA-256
`93e5111c414475e69996fa70cbd6f77e1bcd05b0bf6d0be2ee151bdabc97d49c`.
CRC, identidad del helper y fuentes, EXE/PDB del cliente sin cambios y 13 archivos
de fuentes GPL: **PASS**. Lanzador en C: rechaza el inicio antes de arrancar
cualquier proceso; rutas entrecomilladas y activación de `EMULE_IO_DIAG=1` revisadas.
No se ha arrancado eMule real ni escrito en K:. Reproducción USB/escalado: **PENDIENTE**.

Evidencia privada recuperable: `evidence/build/hang-capture-v5/` (resumen, identidad,
stacks y dumps exclusivamente sintéticos); `evidence/launcher-check-v1/`;
ZIP y `.verification.json` junto a los paquetes anteriores. No eliminar los
ensayos anteriores para ocultar fallos; quedan conservados y separados.

## Referencias de API

Microsoft recomienda un proceso externo para
[MiniDumpWriteDump](https://learn.microsoft.com/en-us/windows/win32/api/minidumpapiset/nf-minidumpapiset-minidumpwritedump).
El escritor usa el contrato de
[exportación de instantáneas PSS](https://learn.microsoft.com/en-us/previous-versions/windows/desktop/proc_snap/export-a-process-snapshot-to-a-file)
y los [callbacks de E/S](https://learn.microsoft.com/en-us/windows/win32/api/minidumpapiset/ne-minidumpapiset-minidump_callback_type)
para identificar la instantánea e imponer la cota de bytes. No se invoca DbgHelp
concurrentemente en el mismo proceso.
