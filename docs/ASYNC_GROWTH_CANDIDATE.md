# Candidato de ampliación normal fuera de recepción — 11-12-2026

## Alcance autorizado y contrato

Miguel autoriza trasladar la ampliación capturada en el segundo dump, conservar
errores/integridad/cierre, ejecutar pruebas técnicas y entregar otro cliente
completo. Es una corrección focalizada de F2, no una reestructuración de IOCP.

La ampliación normal de `FlushBuffer` se admite en el trabajador ya existente de
sincronización (32 trabajos máximo, incluido el activo). No se crea otro hilo ni
se conserva un puntero CPartFile en el trabajo. Solo se transportan un duplicado
ordinario, nombre propio y tamaño mínimo. Un archivo mantiene como máximo una
petición de ampliación pendiente. Saturación: dejar datos PB_READY y reintentar
desde el temporizador; no esperar en recepción ni declarar escrita la información.

El trabajador reabre un handle síncrono independiente y verifica volumen/identidad
contra el duplicado que mantiene vivo el archivo. Solo crece: un objetivo antiguo
no trunca un tamaño mayor. No se mueve el puntero ordinario usado por lectura/hash
ni se usa para la ampliación el handle asociado a IOCP. La reapertura y SetEndOfFile
ocurren fuera de GUI. Los handles se cierran antes de publicar Finished.

Durante el trabajo, FlushBuffer usa el prefijo de tamaño confirmado y evita su
consulta de longitud y corrección final de truncado. Los buffers que ya caben en
ese prefijo pueden enviarse por la ruta IOCP original. Los que exceden el prefijo
siguen PB_READY, con sus datos/gaps conservados, hasta que el propietario observe
el resultado. El temporizador y la pausa saludable siguen atendiendo el trabajo,
también con buffers pequeños; no depende de que llegue otro paquete.

Un error de ampliación se recoge en el hilo propietario y se convierte mediante
CFileException::ThrowOsError, reutilizando el manejador existente de disco lleno,
pausa/error y metadatos. No se publica PB_WRITTEN ni se descarta payload por éxito
de la ampliación. El éxito de datos sigue dependiendo del IOCP y de su verificación.
No se reintenta automáticamente una ampliación fallida mientras el archivo está
pausado por error. La cola conserva además su aviso de error para el propietario.

Cancelación: se difiere mientras la ampliación conserve el duplicado o haya buffers
PB_PENDING del escritor. No se bloquea GUI esperando esos trabajos. En el fallo
inmediato de WriteFile se cierra el handle antes de publicar PB_ERROR, evitando
que el propietario libere el objeto antes de la última operación del trabajador.
Finalización normal sigue exigiendo vaciar buffers y la verificación existente.
Al cerrar la aplicación se drenan las ampliaciones aceptadas antes de parar IOCP,
aprovechando el orden de cierre del servicio. No hay terminación forzada de hilos
ni promesa de tiempo acotado si el dispositivo deja de responder.

## Límites deliberados

- Preasignación completa opcional: conserva SetLength y su escritura centinela
  anteriores. No se redefine su semántica. El perfil de la prueba HDD tenía
  AllocateFullFile=0. Este candidato aborda la ampliación normal de ese caso.
- Sparse/comprimidos: conservan la ruta original; no pasan a crecimiento normal.
- No se cambia el orden IOCP, sus límites de operaciones en vuelo, hashes, formatos,
  fuentes, protocolos ni las referencias. La acumulación del primer dump sigue
  siendo un posible trabajo posterior, no un motivo para ampliar este cambio.
- Siguen otras operaciones síncronas (espacio, metadatos, hash y rutas especiales).
  El cambio no demuestra todavía que desaparezcan todas las paradas del HDD.
- El cierre heredado de IOCP y los fallos de dispositivo/red requieren pruebas
  integrales propias; el test nativo no acredita toda la aplicación bajo esos fallos.
- Identidad no verificable: error explícito; no se amplía un archivo desconocido.

El handle independiente evita el [puntero compartido](https://learn.microsoft.com/en-us/windows/win32/fileio/file-pointers).
La comprobación de identidad usa [GetFileInformationByHandle](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-getfileinformationbyhandle).
SetEndOfFile puede [extender o truncar](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-setendoffile);
el helper comprueba primero el tamaño y solo solicita crecimiento.

## Validación

Test nativo de crecimiento, además de la suite anterior de sync/cola/payload:
trabajador bloqueado con productor libre, archivo real con IOCP, escritura en
prefijo y ampliación independientes, tamaño exacto y contenido, puntero intacto,
objetivo antiguo sin truncado, identidad distinta rechazada, error disco lleno
inyectado, reintento explícito, cierre del propietario con trabajo pendiente,
renombrado diferido y drenaje al cerrar. Solo archivos sintéticos locales.

PASS local MSVC 14.44 /std:c++14 /W4 /WX /O2 /MT /Zi /DEBUG en
`evidence/build/async-growth02`, incluida la revisión de concurrencia del fixture.
[CI 48680454122](https://github.com/Cacheirez/eMule/actions/runs/48680454122): **PASS**, fuentes `6b9f4df52164fcac57221d137ee759260a13ee6c`. Compilación x64 Release referencia/candidato,
ambas suites nativas v141 (sync/payload y crecimiento), TLS 33 comprobaciones,
tres arranques/cierres con código 0 y 36 respuestas WM_NULL en reposo sin timeout.
Perfil conflictivo, registro, asociaciones y autostart simulados preservados.
No acredita comportamiento real con descargas en K:.


Build completo, smoke de aislamiento, EXE/PDB emparejados y paquete: PASS.
Ensayo de Miguel: mejora cualitativa importante, pero persisten congelaciones con
cambio visual temporal de escala. No es aceptación final. Falta dump nuevo durante
esa espera; el contrato DPI del proyecto no se ha modificado.
Pendientes: explicación del bloqueo residual e integridad/reanudación y cancelación bajo carga
real de eMule. La preasignación completa y sparse no se han ejercitado dinámicamente
por este cambio; conservarlas no equivale a declarar su cobertura PASS.
