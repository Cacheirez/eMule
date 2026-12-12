# Arquitectura de descargas: base y límites

Inspección de la base `ac3d52e`; referencias de línea originales en
[PERFORMANCE_DIAGNOSIS.md](PERFORMANCE_DIAGNOSIS.md).

```mermaid
flowchart TD
  A[Hilo GUI: UploadTimer cada 100 ms] --> B[DownloadQueue::Process]
  B --> C[PartFile::Process]
  C --> D[FlushBuffer: longitud, espacio, ampliación]
  C --> E[FlushFileBuffers periódico síncrono]
  F[Recepción: WriteToBuffer] --> G[Lista ordenada de buffers por archivo]
  G --> D
  D --> H[Lista compartida bajo m_lockFlushList]
  H --> I[PartWriteThread: lista privada]
  I --> J[WriteFile OVERLAPPED / IOCP]
  J --> K[PB_WRITTEN / PB_ERROR]
  K --> D
  D --> L[Retirar buffers y verificar partes MD4/AICH/ICH]
  D --> M[SavePartFile / metadatos / copia]
```

`SetTimer(NULL,...)` entrega el callback al hilo que creó el temporizador; la
cadena auditada hace trabajo síncrono en ese hilo. Otros llamadores de estas
funciones existen: no toda llamada a hash ni toda ampliación ocurre en GUI.

`WriteToBuffer` copia o recibe la propiedad del payload y crea la entrada en
`m_BufferedData_list`. `FlushBuffer` entrega punteros a la cola de escritura;
el worker toma las entradas bajo el bloqueo y llama `WriteBuffers` después de
soltarlo. El buffer sigue vivo hasta que el propietario procesa el estado de
finalización y `DeleteWrittenItem` libera datos/entrada. No hay copia de payload
por pasar de lista compartida a privada.

El buffer por archivo tiene umbrales temporales/de tamaño; el exceso provoca
`FlushBuffer`, que no espera necesariamente a liberar los datos pendientes.
En la ruta inspeccionada no se ha encontrado un límite global duro de bytes ni
un máximo de I/O emitidas: el worker vacía su lista mientras sigue activo.
Esto **no prueba** crecimiento ilimitado durante una descarga real; faltan medir
los controles de recepción y su interacción bajo carga sostenida.

Puntos que requieren auditoría dinámica antes de mover trabajo: acceso compartido
a `m_hpartfile`/`m_hWrite`, estados `flushed`, `m_iWrites`, listas y señales de
despertar; `volatile` por sí solo no establece propiedad/sincronización C++.
El cierre del worker espera un evento y la fuente denomina su limpieza de I/O
pendientes "Improper termination". No se diagnostica una carrera concreta ni
se cambia este contrato sin demostrarla. Cancelación/destrucción deben invalidar
trabajo y esperar a que dejen de usarse handles/punteros antes de liberarlos.

Evolución propuesta, condicionada a medidas: barreras de persistencia identificadas
por generación sobre IOCP existente; primero drenar escrituras anteriores, luego
sincronizar fuera de GUI y comunicar resultado. Mantener el estado sucio si falla;
ningún metadato debe anunciar como persistente un rango cuya escritura no terminó.
Acotar una barrera pendiente por archivo, preservar cancelación/cierre y registrar
errores. La sincronización lenta puede frenar al worker y necesitar planificación
posterior; no se resuelve con lanzar hilos por archivo.

Agrupar contiguos solo si latencia/IOPS lo justifican y sin cambiar límites de parte
ni semántica de errores. Control de flujo global y concurrencia adaptativa quedan
para una fase posterior, con colas/memoria medidas. No hay cambio de protocolo,
GUI, persistencia ni formato de disco en esta instrumentación.
