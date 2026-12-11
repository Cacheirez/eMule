# Dump 8: IO32 confirmado, backup de metadatos y reintentos de K:

## Identidad y criterio de resultado

Captura del 11-12-2026 15:50:24 Europe/Madrid (14:50:24Z), proceso activo
5 min 35 s. Imagen `K:\eMule-Prueba-IO32\emule.exe`, fuente `6990c84`, PDB GUID
`8dd46406-ec0a-4e6d-9878-00b8db1e60ea`, age 1, comprobados en CodeView antes de
cargar símbolos. Dump de 338.011.508 bytes; SHA-256
`71da57332df81aed21c3b0b84971afd896abb2a03972a6dcefe1ee47a4daa718`.

**El límite IO32 funciona; la aceptación de ausencia de bloqueos NO se alcanza.**
Miguel confirma que no depende de abrir Preferencias. Este dump demuestra una
ruta diferente: metadatos de una descarga nueva, no el INI de Preferencias.

## Espera de la interfaz

```text
CSearchListCtrl::OnCommand / DownloadSelected
CDownloadQueue::AddSearchToDownload
CPartFile::CPartFile / CreatePartFile
CPartFile::SavePartFile
CopyFileW / CopyFileExW
BaseCopyStream / NtWaitForSingleObject
```

Se guarda el `.part.met` inicial y se espera al crear su copia de recuperación
`.part.met.bak`. El código ya ha escrito/cerrado el temporal y realizado el
reemplazo; está en el backup posterior (`bDontOverrideBak=false`). No es la
ampliación de datos ni el diálogo de Preferencias. No publicar el nombre del archivo.

Con el anillo y frecuencia QPC 10.000.000, el scope BackupMetadata lleva abierto
**al menos 11.012,9832 ms** hasta el último evento disponible; SaveMetadata, al
menos 11.298,519 ms. La duración final sigue desconocida. Es un límite inferior,
no una afirmación de duración total ni un timeout fijo del programa.

El guardado transaccional actual se inspecciona en SavePartFile: escritura del
temporal → CommitAndClose → MoveFileEx con REPLACE_EXISTING/WRITE_THROUGH →
CopyFile para backup. No se elimina ninguna etapa ni se declara éxito de otra
ruta. Sacar solo una llamada sin conservar el contrato no sería una corrección
de persistencia completa.

## Estado de IO32 y datos

| Medida | Valor |
|---|---:|
| Máximo del proceso, m_peakInFlight | 32 |
| Máximo del anillo WriteInFlight | 32 |
| Lista de E/S enviada/reservada | 15 |
| Estado kernel de esas 15 | STATUS_PENDING en las 15 |
| Cola local sin enviar | 22 |
| Cola entrante sin enviar | 4.720 |
| Error del puerto | 0 |
| Servicio sync/growth activo | 0 trabajos, primer error 0 |
| Payload retenido | 105.817.465 bytes (100,92 MiB) |
| Guarda de recepción | pausada |

La guarda sigue pausada por la histéresis 128/64 MiB hasta bajar al umbral bajo;
no es una fuga acreditada. El trabajador está en WriteFile mientras la interfaz
espera el backup. El límite impide miles de envíos al kernel, pero la aplicación
todavía puede acumular payload y conservar trabajo en su cola propia.

Anillo: 8.192 eventos / 37,4647292 segundos, secuencia 145.665, cero colisiones
registradas; puede haber sobrescritura circular. Mayores valores terminados:
WriteFile 4.510,864 ms, encolado→retirada 167.829,580 ms y edad antes del envío
200.380,578 ms. Incluyen colas/software y no son latencias físicas aisladas del
disco. Las métricas anteriores a la captura tampoco fijan la duración final del
backup actualmente abierto. La espera ya visible en GUI es suficiente para
explicar «No responde» sin atribuirlo a DPI.

## Evidencia del almacenamiento, con tiempos contrastados

La asociación de partición/unidad identifica **K: como disco 9, USB**, tamaño
999.501.594.624 bytes. El proveedor de almacenamiento lo presenta Healthy/Online;
ese estado resumido no acredita ausencia de problemas o salud SMART.

La consulta System con XPath y tiempos UTC explícitos 14:45–15:00Z encuentra dos
avisos **disk 153 del disco 9**, posteriores a la captura:

| UTC del XML de evento | Europe/Madrid | Relación con la captura |
|---|---|---|
| 14:51:27,2256575Z | 15:51:27 | 63 s después |
| 14:54:10,9872418Z | 15:54:10 | 227 s después |

Windows informa de operaciones de E/S reintentadas. Microsoft describe el evento
153 como [timeout/reintento asociado a sobrecarga del subsistema de almacenamiento](https://learn.microsoft.com/en-us/troubleshoot/windows-server/backup-and-storage/troubleshoot-data-corruption-and-disk-errors).
No demuestra por sí solo una avería física del medio, un cable defectuoso ni cuál
de esos componentes es responsable. Tampoco se atribuye el evento posterior a una
solicitud concreta de eMule o de este backup. Sí es evidencia independiente de que
K: registra reintentos cerca del episodio.

Una primera consulta con DateTime devolvió un evento de 13:46:53Z, fuera de la
ventana pretendida. Se contrastó el SystemTime del XML y se corrigió la selección
con XPath UTC. No usar ese primer resultado como si hubiera ocurrido al capturar.
La lectura de contadores de fiabilidad vía CIM no estuvo disponible por acceso al
recurso; no se obtuvieron valores SMART ni se reintentó con cambios de permisos,
instalaciones o herramientas globales. No se ejecutó reparación, carga sintética
ni prueba de escritura sobre K:.

## Siguiente trabajo recomendado

1. **Contrato asíncrono de `.part.met` y backup:** snapshot coherente en propietario,
   secuencia de commit/reemplazo/backup, creación inicial y estado de preparación,
   errores, cancelación, cierre y recuperación. Datos comerciales y formatos intactos.
   No quitar backups, flushes ni WRITE_THROUGH para aparentar respuesta.
2. Implementación/pruebas/candidato solo tras delimitar ese alcance. El éxito de
   IO32 no autoriza automáticamente toda la persistencia INI/metadatos del cliente.
3. En paralelo como propuesta separada, comprobación no destructiva del camino
   de almacenamiento USB K: y su fiabilidad; los datos actuales no identifican el
   componente responsable. No modificar drivers, timeouts o conexiones en caliente.
4. Después, ensayo del candidato pertinente. No pedir otro dump genérico de esta
   misma espera para demostrar que existe.

No hay un nuevo binario por este análisis. Las dos líneas —respuesta de la GUI y
latencia/reintentos del dispositivo— deben distinguirse: liberar la interfaz no
convierte un HDD que reintenta operaciones en un almacenamiento de baja latencia.

## Recuperación privada

`evidence/hdd-io32-dump8/`: copia del dump, `identity.json`, `summary.json`,
`summarize.py`, stacks/logs de símbolos correctos, `ring.bin`, `events.csv`,
`events-summary.txt` y eventos System privados. Scripts con direcciones/layout
específicos del build y de esta ejecución, no utilidades genéricas para otros dumps.
No se publican dumps, capturas, valores de configuración, LBAs/PDO ni logs crudos.
No se modificó, cerró ni reinició el proceso; build/CI no se repiten sin código nuevo.
