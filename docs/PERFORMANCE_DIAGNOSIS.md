# Diagnóstico de rendimiento — evidencia y reproducción

## Qué está confirmado

La comparación HDD/NVMe descrita por Miguel vincula el síntoma al almacenamiento;
no identifica por sí misma la operación responsable. No se ha reproducido aquí.
El [antecedente #14](https://github.com/SomeSupport/eMule/issues/14) describe
problemas desde 0.70a y tiene otro informe coincidente; no incluye una medición
que demuestre que IOCP sea la causa.

Referencias **a la base original**, no a los números tras instrumentarla:

| Hallazgo estático | Fuente original | Interpretación |
|---|---|---|
| Temporizador 100 ms → cola → archivo | [UploadQueue:85](https://github.com/irwir/eMule/blob/ac3d52eafd88e9f6d9e0c2204c6dbead18db750b/srchybrid/UploadQueue.cpp#L85), [875](https://github.com/irwir/eMule/blob/ac3d52eafd88e9f6d9e0c2204c6dbead18db750b/srchybrid/UploadQueue.cpp#L875), [DownloadQueue:406](https://github.com/irwir/eMule/blob/ac3d52eafd88e9f6d9e0c2204c6dbead18db750b/srchybrid/DownloadQueue.cpp#L406) | Trabajo síncrono desde el hilo del temporizador GUI |
| `FlushFileBuffers` a los 31 s | [PartFile:2190](https://github.com/irwir/eMule/blob/ac3d52eafd88e9f6d9e0c2204c6dbead18db750b/srchybrid/PartFile.cpp#L2190) | Marca establecida al retirar escritura completada en `DeleteWrittenItem:4493`; no son 31 s desde el inicio de toda descarga |
| Longitud, espacio libre y ampliación síncronos | [PartFile:4004](https://github.com/irwir/eMule/blob/ac3d52eafd88e9f6d9e0c2204c6dbead18db750b/srchybrid/PartFile.cpp#L4004), 4044, 4062 | La asignación por byte extra usa worker; no toda ampliación sale de GUI |
| Hash de partes desde `FlushBuffer` | [PartFile:4128](https://github.com/irwir/eMule/blob/ac3d52eafd88e9f6d9e0c2204c6dbead18db750b/srchybrid/PartFile.cpp#L4128), 4160, 3080; [KnownFile:922](https://github.com/irwir/eMule/blob/ac3d52eafd88e9f6d9e0c2204c6dbead18db750b/srchybrid/KnownFile.cpp#L922) | Lecturas síncronas de 8 KiB más MD4/AICH; otras rutas de hashing ya tienen hilo |
| Metadatos, reemplazo y copia | [PartFile:1159](https://github.com/irwir/eMule/blob/ac3d52eafd88e9f6d9e0c2204c6dbead18db750b/srchybrid/PartFile.cpp#L1159), 1437, 1453, 1462; [OtherFunctions:311](https://github.com/irwir/eMule/blob/ac3d52eafd88e9f6d9e0c2204c6dbead18db750b/srchybrid/OtherFunctions.cpp#L311) | `_commit` depende de preferencias/cierre; el reemplazo usa WRITE_THROUGH. No afirmar que siempre se hace `_commit` |
| Escritura fuera del bloqueo de traspaso | [PartFileWriteThread:82](https://github.com/irwir/eMule/blob/ac3d52eafd88e9f6d9e0c2204c6dbead18db750b/srchybrid/PartFileWriteThread.cpp#L82), 89, 118, 140 | Se confirma el hallazgo previo; el bloqueo aún puede competir al mover muchas entradas |
| Caché de barras de progreso | [DownloadListCtrl:429](https://github.com/irwir/eMule/blob/ac3d52eafd88e9f6d9e0c2204c6dbead18db750b/srchybrid/DownloadListCtrl.cpp#L429), 642; UpdateItem:362 | Hay bitmap y caducidad; UpdateItem invalida. No se justifica reescribir el dibujo sin medir |

## Comparación histórica focalizada

| Versión/SHA | Cambio relevante verificado con `git diff -w` |
|---|---|
| 0.60d / `033762b` | `FlushBuffer(forcewait,...)`; hilo de asignación separado. No aparece el `FlushFileBuffers` periódico de Process |
| 0.70a / `ef58358` | Introduce PartFileWriteThread/IOCP, marca de sincronización de 31 s; cambia asignación/vida de buffers |
| 0.70b / `1398352` | Cambia despertar del worker (idle/work/new-data), registro de errores; conserva sync periódico; difiere guardado de metadatos 29 s |
| 0.72a / `ac3d52e` | Conserva esa arquitectura; elimina SEQUENTIAL_SCAN del handle de escritura; corrige `ASSERT` de asignación a comparación y comprueba handle en asignación |

Esto es una comparación de las rutas solicitadas, no una auditoría exhaustiva de
todas las regresiones entre versiones. La firma de un bloqueo debe contrastarse
con pilas/timestamps del proceso que realmente lo presenta.

## Instrumentación implementada y límites

`srchybrid/DownloadIoDiagnostics.h`: 8192 ranuras de 88 bytes (720896 bytes),
QPC, id de hilo, dirección del objeto, tipo, inicio/fin, duración, valor y profundidad.
Sin memoria dinámica, esperas por una ranura, archivo de log ni OutputDebugString.
Los productores comparten atómicos y descartan si una ranura está ocupada; no se
afirma coste nulo ni comportamiento de tiempo real. Preserva `GetLastError`.
Se activa **antes de arrancar** con `EMULE_IO_DIAG=1`; por defecto no registra.

| Métrica | Cobertura preparada |
|---|---|
| Timer / cola / Process / FlushBuffer | Inicio y fin; intervalos del timer como indicador de atasco, no latencia real de clic |
| Sync, longitud, espacio, SetLength principal | Scopes; el SetLength del worker/fallback no está desglosado todavía |
| Hash / metadatos / commit / replace / copia | Scopes de rutas auditadas; HashRead incluye lectura y CPU |
| Bloqueo de cola | Tiempo de adquisición en productor/worker; no todos los bloqueos del programa |
| Cola IOCP | Tamaño individual y nº restante privado, antigüedad desde encolado hasta emisión/finalización, nº de I/O en finalización; sin snapshot global atómico de todas las listas |
| Memoria | Payload global contado en alta/liberación y snapshot por archivo; no incluye overhead de listas, sockets, descompresión ni working set |
| Velocidad / GUI | Tasa de descarga ya calculada por el motor; coste/frecuencia DrawItem/UpdateItem; sonda externa WM_NULL |

La ventana temporal del anillo depende de la carga: puede ser muy corta. Se
sobrescriben eventos viejos; no sumar duraciones de scopes anidados como costes
independientes. Los punteros solo identifican durante la vida del objeto y pueden
reutilizarse. El anillo se lee **con todos los hilos detenidos o desde un dump**;
no ofrece API de lectura concurrente. `g_dropped` cuenta colisiones, no sobrescritura.
Durante la inicialización concurrente pueden omitirse eventos/altas del contador;
contrastar payload global con snapshots antes de tratarlo como un total absoluto.
Las mediciones incompletas no acreditan los umbrales de aceptación.

## Reproducción segura HDD/NVMe

1. Preparar copias portables/configuraciones nuevas, carpetas Temp/Incoming exclusivas
   de prueba y fuente controlada en otro equipo/instancia aislada. Comprobar las rutas
   activas antes de descargar. No reutilizar configuración ni descargas reales.
   **Una carpeta portable por sí sola no garantiza aislamiento:**
   `CPreferences::GetDefaultDirectory` (Preferences.cpp:2866 y siguientes) puede
   escoger configuración existente en LocalAppData/ProgramData o forzada por
   `HKCU\Software\eMule\UsePublicUserDirectories`. `-ignoreinstances` solo cambia
   el control de instancia, no las rutas. Hacer el primer arranque en una VM limpia
   o perfil de pruebas cuya selección de directorios se haya comprobado, con
   `config/preferences.ini` nuevo, Temp/Incoming nuevos y puertos de prueba.
   No arrancar el EXE de diagnóstico sobre el perfil habitual de Miguel para
   comprobar luego si usó las rutas correctas. El 08-12-2026 autoriza el smoke en
   runner efímero: `tools/diagnostics/Test-Isolated.ps1` fuerza directorio del EXE
   mediante HKCU solo en ese runner y bloquea la red por ejecutable. El script
   rechaza un perfil eMule ya existente y entornos distintos de GitHub-hosted.
2. Generar en una carpeta nueva: `python tools/diagnostics/make_synthetic.py D:\EmuleLab\source-run01 --count 4 --mib 256`.
   Guardar los SHA-256. Compartir estos archivos por eMule desde la fuente controlada;
   verificar sus hashes de red sin modificar protocolos.
3. Comparar 0.70b observada, 0.72a original y 0.72a instrumentada; mismos datos,
   opciones de buffer/asignación/commit, versión de Windows, red y carga de fuente.
   Registrar filesystem/USB/caché/antivirus/espacio libre. Primero una descarga, luego
   cuatro, al menos 10 minutos o hasta bloqueo. Repetir HDD/NVMe en orden alternado;
   declarar si la fuente no alcanza una tasa suficiente para reproducir.
4. Antes de abrir el ejecutable instrumentado: `$env:EMULE_IO_DIAG='1'`. Recoger
   memoria de proceso, latencia/cola/bytes de disco con PerfMon y la tasa del motor.
   Guardar las capturas en NVMe. Medir GUI externamente, indicando el PID de prueba:
   `./tools/diagnostics/Measure-UiLatency.ps1 -ProcessId 1234 -CsvPath D:\EmuleLab\ui-run01.csv`.
   WM_NULL cada ~1 s con timeout de 500 ms es una sonda; puede perder congelaciones
   breves y no demuestra respuesta visual/entrada completa. Esos criterios siguen pendientes.
5. Si se congela, capturar con [ProcDump](https://learn.microsoft.com/sysinternals/downloads/procdump):
   `procdump64 -ma -h -n 1 1234 D:\EmuleLab\dumps`. `-h` exige ventana sin
   respuesta al menos 5 s; **no detecta el umbral de 500 ms**. Para captura inmediata:
   `procdump64 -ma 1234 D:\EmuleLab\dumps\hang-now.dmp`.
   Alternativa: Visual Studio, adjuntar nativo, Break All, guardar dump con heap.
6. Abrir dump con EXE/PDB coincidentes en WinDbg; `.reload`, `~* kb`, `!analyze -hang`.
   Localizar símbolo con `x emule!*g_slots*`, examinar `g_frequency` y `g_dropped`.
   Exportar **por la dirección obtenida**, no una dirección inventada:
   `.writemem D:\EmuleLab\ring.bin <direccion_g_slots> L0n720896`.
   La [orden de WinDbg](https://learn.microsoft.com/en-us/windows-hardware/drivers/debuggercmds/-writemem--write-memory-to-file-)
   copia bytes literalmente; exportación con PDB/layout real de eMule aún pendiente.
   Decodificar con `python tools/diagnostics/decode.py D:\EmuleLab\ring.bin --frequency <QPC_Hz> --csv D:\EmuleLab\events.csv`.
7. Tras completar, verificar SHA-256 de los archivos recibidos. Comparar percentiles,
   máximo/timeout de GUI, throughput, memoria y pila con/sin instrumentación. Conservar
   dumps en privado: incluyen memoria del proceso; están excluidos de Git.

## Hipótesis y primera corrección propuesta

**Confirmado estáticamente:** existen las rutas bloqueantes y el paso por GUI.
**Pendiente:** cuál domina el síntoma, duración real, contención, crecimiento de
memoria, random I/O y relación entre sync/metadata/hash/driver USB/antivirus.

Primera candidata: convertir la sincronización periódica en una barrera acotada
del worker existente con resultado asíncrono al propietario. Solo si captura/pilas
la implican. Drenar las escrituras anteriores, preservar errores/estado sucio,
ordenar metadatos y resolver cierre/cancelación antes de mover la llamada. No
basta con trasladar el `FlushFileBuffers` y borrar la marca a los 31 s.
Si predominan SetLength/hash/metadatos, cambiar la prioridad con esas evidencias.

No se ha aplicado ninguna corrección de fase 2. Completar preparación+diagnóstico
se estima provisionalmente en 2–5 jornadas de ingeniería una vez disponibles las
dependencias y el equipo de reproducción; incertidumbre alta. La corrección y
validación de fallos no se estiman con fiabilidad sin esa evidencia.
