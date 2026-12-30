# Límite de escrituras simultáneas — contrato F2 autorizado 11-12-2026

La distinción entre error del puerto y finalización fallida sigue el contrato de
[GetQueuedCompletionStatus](https://learn.microsoft.com/en-us/windows/win32/api/ioapiset/nf-ioapiset-getqueuedcompletionstatus).
En recuperación se solicita [CancelIo desde el hilo emisor](https://learn.microsoft.com/en-us/windows/win32/fileio/cancelio)
y se espera el resultado; solicitar cancelación no equivale a haber terminado la E/S.

## Objetivo y alcance

Miguel autoriza publicar el informe técnico sin dumps/capturas, continuar con el
límite de escrituras y entregar otro cliente completo para el HDD. Los cuatro
dumps de la misma ejecución alcanzan 9.391 solicitudes pendientes en Windows y
muestran la GUI esperando backups INI en K:. Este bloque limita la presión de
descargas sobre el dispositivo; **no traslada todavía CIni/Preferencias a otro
hilo ni cambia su ubicación**. Comparación posterior con el mismo almacenamiento.

## Contrato de cola

- Hasta **32 peticiones enviadas sin finalización retirada**, incluso si WriteFile
  devuelve éxito inmediato. Es una cota inicial conservadora, no un óptimo medido.
- Cola local de preparación de hasta 32; el resto permanece en la cola de eMule,
  con buffers propios y la guarda de payload 128/64 MiB sin desactivar.
- Se retiran todas las finalizaciones disponibles antes de otro lote. Cada turno
  admite como máximo 32 intentos, incluidos fallos inmediatos; no depende de que
  llegue otro paquete para continuar una lista parcialmente enviada.
- Un wake coalescido por productor, consumido antes de recoger su cola. Poll de
  seguridad a 1 s si falla PostQueuedCompletionStatus. No se duerme con trabajo
  local y huecos libres. El cierre usa la misma vía, sin terminar hilos a la fuerza.
- El algoritmo `BoundedWritePump::Run` es el mismo en aplicación y fixture nativo.
  IOCP sigue siendo la plataforma de E/S; no cambia formatos, hashes ni protocolos.

## Errores, propiedad y ciclo de vida

El contador por archivo pasa a contar trabajo **admitido**, tanto en cola como en
kernel. Se incrementa bajo el lock de admisión, incluido el centinela de asignación
completa, y se retira exactamente una vez en fallo no enviado o finalización.
Cancelación difiere mientras ese contador sea positivo o haya buffers PB_PENDING,
además de los trabajos de sync/growth y operaciones que ya se comprobaban.

El bookkeeping OVERLAPPED y su nodo se asignan **antes** de WriteFile; si falla la
reserva no hay operación del kernel apuntando a memoria liberada. Un fallo de
reserva de la cola del productor desbloquea y despierta el trabajo ya admitido.
La transferencia a la lista local copia primero y retira después el nodo entrante.

Una finalización con GetQueuedCompletionStatus FALSE y OVERLAPPED no nulo sigue
siendo una finalización: se conserva su error y se libera su hueco. Una transferencia
corta sin error se clasifica ERROR_WRITE_FAULT. No se publica PB_WRITTEN para fallos.
Se retira el contador antes de publicar el último estado de un buffer: PB_PENDING
lo mantiene vivo hasta esa publicación. No se usa el archivo/buffer después.
Los handles de un archivo con otras solicitudes vivas no se cierran por el fallo
aislado de otra. Los fallos del centinela se comunican al propietario explícitamente.

EndThread cierra la admisión bajo el mismo lock de los productores, drena el
servicio sync/growth mientras IOCP sigue operativo y después pide parar el pump.
El pump drena todo lo admitido antes de salir. No se descartan las OVERLAPPED para
simular cierre. Si falla el puerto, se rechazan los trabajos sin enviar, se solicita
CancelIo desde el hilo emisor y se esperan resultados de los ya enviados antes de
liberar sus contextos. Es recuperación excepcional; el caso completo de puerto
roto con CPartFile real no queda acreditado por el fixture.

Un disco que no responde puede prolongar el cierre: no se promete un timeout
seguro ni se fuerza TerminateThread. El nuevo límite no cambia ese hecho físico.
Tampoco se afirma que todas las pausas de GUI desaparezcan: CIni, metadatos,
hash, consultas y preasignación completa conservan operaciones síncronas.

## Evidencia y límites de pruebas

PASS local MSVC 14.44 /std:c++14 /W4 /WX /O2 /MT /Zi /DEBUG, logs conservados en
`evidence/build/bounded-io01`. Las suites anteriores sync/payload y crecimiento
se vuelven a ejecutar porque comparten la ruta de propiedad/cierre afectada.

La nueva suite usa archivos reales, IOCP y el pump de producción:

- 1.101 trabajos admitidos: 70 fallos inmediatos de disco lleno inyectados, una
  finalización corta sintética y 1.030 escrituras correctas; máximo observado 32.
  Contenido exacto de dos archivos, con offsets intercalados y regiones no escritas.
- Cierre con el lote completo retenido: no libera contextos mientras siga retenido,
  rechaza admisión nueva y termina los trabajos aceptados después de liberarlo.
- Productor tardío: 17 trabajos y luego 257 más; progreso con notificaciones
  suprimidas y sin nuevos paquetes para rellenar la cola; cierre drena los 274.
- Cancelación real de una lectura de pipe pendiente desde el hilo emisor: packet
  IOCP fallido con OVERLAPPED, ERROR_OPERATION_ABORTED preservado y retirada única.
  Este caso prueba el canal de error común; no simula un fallo físico de escritura.
- Puerto inválido sin solicitudes: error explícito; finalización corta no escrita.

No se han ejercitado disco realmente lleno, desconexión USB ni toda la cancelación,
persistencia `.part.met`, MD4/AICH o cierre de la aplicación bajo carga de red real.
No extrapolar el PASS del planificador a esos casos. Build/smoke propios y paquete
verificado: PASS. Dump 8 del ensayo HDD confirma máximo 32, pero GUI se bloquea
en backup `.part.met` al crear otra descarga. Aceptación final NO CONSEGUIDA.
Informe [HDD_DUMP8_IO32_METADATA.md](HDD_DUMP8_IO32_METADATA.md).
No se ha ejecutado automáticamente sobre K:.

[CI 48769857626](https://github.com/Cacheirez/eMule/actions/runs/48769857626): **PASS**, fuente `6990c8459f403e6ba2ef72ef8c600234d8bce99d`.
Tres suites nativas v141 (sync/payload, crecimiento y pump IOCP), compilación
referencia/candidato x64 Release, TLS 33 comprobaciones; tres arranques/cierres
con código 0 y 36 respuestas WM_NULL en reposo sin timeout. Perfil conflictivo,
registro, asociaciones y autostart simulados preservados. Sin descargas/HDD real.


## Diagnóstico añadido

`m_peakInFlight` conserva el máximo del proceso, incluso sin registrador.
`WriteInFlight` se añade al final del enum y del decoder, manteniendo números y
layout anteriores. Registra profundidad actual y cota en admisión/retirada.
Un dump del candidato anterior necesita su PDB anterior; el nuevo se entregará
con símbolos emparejados. Dumps y capturas siguen excluidos de GitHub.
