# Cuatro capturas del bloqueo prolongado — 11-12-2026

## Resultado comprobado

Los dumps 3–6 son del mismo proceso `0x47fc`, candidato `6b9f4df`, PDB GUID
`94041a7e-33ba-45e8-b9b3-778ac1ae8388`, age 1. Se ha comprobado el identificador
en los módulos de cada dump, sin forzar carga de símbolos incompatibles.

La interfaz está detenida al cerrar Preferencias y guardar sus archivos INI:

```text
CPreferencesDlg::OnDestroy
CPreferences::Save
CPreferences::SavePreferences / SaveStats
CIni::Store
CopyFileW / CopyFileExW
espera de Windows dentro de BaseCopyStream
```

En el dump 3 se copia `config/preferences.ini` a su backup; en 4–6 se ha pasado
a SaveStats y se copia `config/statistics.ini`. Nombres comprobados en memoria
en 3 y 6. El paquete portable guarda esos archivos en su carpeta de K:.
No se han leído ni publicado los valores de configuración ni nombres de descargas.

Los símbolos públicos de KERNELBASE/ntdll confirman BaseCopyStream. La primera
resolución solo por exports daba un nombre cercano a tracking: no atribuir esta
espera a un servicio de seguimiento a partir de ese nombre impreciso.

**No es SetLength ni el flush periódico en las capturas aportadas.** El trabajador
de sync/growth está esperando su evento, outstanding cero y primer error cero.
El cambio de escala visual acompaña a «No responde»; no hay evidencia para culpar
al DPI de esta espera ni para modificar el manifest o desactivar el ghosting.

## Evolución de la cola

Hora Europe/Madrid. Primera a última captura: 175 segundos. El cambio de
SavePreferences a SaveStats demuestra progreso entre guardados; no afirmar que
una única llamada permanezca bloqueada 175 segundos de forma continua.

| Dump | Hora | Guardado GUI | Local sin enviar | Entrante sin enviar | Enviadas sin retirar IOCP | Estado kernel pendiente |
|---|---|---|---:|---:|---:|---:|
| 3 | 11:31:52 | Preferencias | 3.720 | 4.684 | 1.701 | 1.700 |
| 4 | 11:32:39 | Estadísticas | 1.911 | 0 | 7.504 | 7.495 |
| 5 | 11:34:02 | Estadísticas | 0 | 0 | 9.391 | 9.391 |
| 6 | 11:34:47 | Estadísticas | 0 | 0 | 9.332 | 9.332 |

Los estados de OVERLAPPED se han recorrido en memoria con el layout del PDB:
`0x103` pendiente; los restantes 1/9 de las primeras capturas son estado cero.
No confundir las 9.332 operaciones del dump 6 con notificaciones terminadas que
eMule simplemente no recoge. Siguen pendientes en Windows y el trabajador espera
GetQueuedCompletionStatus. Hay avance real, pero muy lento, entre 5 y 6.

El código de WriteBuffers aún envía toda su lista antes de retirar finalizaciones,
sin una cota específica de operaciones IOCP en vuelo. La guarda de payload no es
esa cota. Las esperas del guardado de configuración y las miles de escrituras
coinciden; los dumps no prueban una causalidad física única ni un defecto del HDD,
USB o controlador. Sí justifican revisar esta admisión antes de seguir acumulando
peticiones, y eliminar el guardado síncrono de configuración de la interfaz o
separar su ubicación del dispositivo lento para una comparación controlada.

## Recepción y registrador

En las cuatro capturas: payload 127.480.405 bytes (121,57 MiB), guarda pausada.
Es coherente con la histéresis 128/64 MiB: no reanuda hasta bajar de 64 MiB.
No se acredita una fuga. El propietario detenido no puede retirar buffers escritos;
no se debe desactivar la protección de memoria para mantener recepción ilimitada.

Ventanas conservadas del anillo: 18,856 s, 2,425 s, 100,961 s y 139,287 s.
Secuencias finales: 4.050.609, 4.077.273, 4.084.943 y 4.085.002. Cero colisiones
registradas; sigue existiendo sobrescritura circular. La mayor ventana del dump 6
se debe al bajo ritmo de eventos durante la espera, no a otra capacidad del anillo.

En el dump 6: WriteFile terminado de hasta 34.760,885 ms; edad al enviar de hasta
113.988,537 ms; intervalo encolado→retirada de hasta 225.048,887 ms. Son medidas
del software con colas y esperas, no latencias físicas aisladas del dispositivo.
En el historial del dump 3, SaveMetadata llega a 738,209 ms (incluye backup y
reemplazo). Los guardados INI actuales no tienen scopes propios en el registrador;
su espera se identifica por las pilas, no inventando una duración de evento INI.

Se consultó System para errores/avisos/críticos en 11:25–11:40 Europe/Madrid:
el cmdlet devolvió «No events were found that match the specified selection
criteria». No es una comprobación general de salud del disco. La primera consulta
con permisos de sandbox no pudo leer el registro; la consulta fuera del sandbox
no devolvió coincidencias. No hay evidencia adicional de reset/timeout en esa
selección, ni se ha probado que el dispositivo esté libre de problemas.

## Siguiente trabajo recomendado

1. **Contrato de admisión IOCP acotada:** límite de trabajos en vuelo, alternancia
   de envío/finalizaciones, progreso sin nuevos paquetes, errores, cancelación y
   cierre. Una cola parcialmente enviada no debe quedarse sin despertar.
2. Implementar y probar el contrato con archivos sintéticos antes de otro cliente.
   No usar un cambio de DPI ni retirar garantías de memoria/persistencia.
3. Evaluar por separado configuración/estadísticas: la copia portable puso también
   config en K:, mientras la configuración habitual leída al preparar el paquete
   estaba en el NVMe. Mantener aislamiento del perfil habitual. Una comparación
   con config nueva en NVMe y temporales en K: no equivale por sí sola a arreglar
   el guardado del programa ni justifica otra cuenta Windows.
4. Después, nuevo ensayo acotado del candidato correspondiente. No se requieren
   más volcados genéricos del mismo estado para identificar estas rutas.

No hay un nuevo ejecutable ni una corrección aplicada por este análisis. F2 sigue
sin aceptación completa. El siguiente paso debe definirse con el alcance anterior,
sin convertirlo en una reestructuración general de toda la persistencia.

## Recuperación privada

Copias de los cuatro dumps, SHA-256, GUID/age y resúmenes guardados en
`evidence/hdd-residual-20261211/`: `summary.json`, `summarize.py`, `stacks-*.log`,
`queues-*.log`, `ring-*.bin`, `events-3.csv`, `events-6.csv`, logs de símbolos y
de nombres INI. Los tamaños están alrededor de 403,6 MB por dump. El script usa
direcciones exclusivas de esta ejecución y offsets comprobados: no es genérico.

No se modificó ni reinició el proceso ni se tocaron sus descargas. Solo se
descargaron símbolos públicos del sistema por identificador; no se subieron dumps
ni capturas privadas a servicios externos o GitHub. No se repitió build/CI porque
no hay cambios de código.
