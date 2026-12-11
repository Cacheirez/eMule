# Plan y control operativo

## Siguiente tarea única

**PUBLICACIÓN AUTORIZADA POR MIGUEL EL 11-12-2026:** publicar el informe técnico y
su relevo; nunca dumps, capturas ni datos de descargas. La autorización expresa
resuelve el rechazo anterior de auto-review. Se conservan originales y logs en local.

**F2-METADATA — AUTORIZADO, EN CURSO:** Miguel autoriza implementar el guardado
`.part.met`/backups fuera de GUI, pruebas técnicas y otro ejecutable completo.
Contrato e implementación local con snapshots, creación inicial, commit/reemplazo,
errores/reintento, cancelación, cierre y recuperación. Cuatro suites nativas locales
PASS. Siguiente tarea única: compilación completa y CI con creación/recarga real
de metadata sintética, antes de empaquetar y entregar para prueba humana en K:.
No iniciar toda la persistencia ni suprimir backups/flushes. Contrato y límites
en `docs/ASYNC_METADATA_CANDIDATE.md`; diagnóstico en `docs/HDD_DUMP8_IO32_METADATA.md`.

**F2-IO32-HDD — BLOQUEO REPRODUCIDO, NO ACEPTADO:** dump 8 sí es `6990c84` y su
PDB correcto. Máximo 32 y 15 solicitudes pendientes al capturar: la cota funciona.
GUI en CopyFile de `.part.met.bak` al crear otra descarga, no en Preferencias ni
ampliación; espera registrada al menos 11 s. En System hay reintentos disk 153
del disco USB 9 = K: a los 63 y 227 s posteriores a la captura. No prueba defecto
físico único; contadores CIM no disponibles. Separar respuesta GUI de latencia USB.
No hace falta otro dump genérico. Código sin cambios, sin otro ejecutable ni CI
repetida. Lecturas de instalación/eventos/disco solamente; ningún test de carga K:.

**F2-IOCP COMPLETADO TÉCNICO:** contrato, límite 32, progreso, errores y drenaje
implementados y comprobados. Fuente `6990c84`, CI `48769857626` PASS; EXE/PDB y paquete
completo verificados. Informe técnico publicado con autorización expresa, sin
dumps ni capturas. No se ha modificado el guardado INI ni su ubicación; tampoco
se ha aceptado el resultado real. Contrato `docs/BOUNDED_IOCP_CANDIDATE.md`.

**F2-RESIDUAL-DUMP COMPLETADO:** hilo GUI en backup INI al cerrar Preferencias:
primero preferences.ini, después statistics.ini, en K:. Sync/growth inactivos y
sin errores. Existe progreso entre capturas; no afirmar una única espera continua.
No atribuir la causa al DPI ni al servicio de tracking por nombres de exports.
Evaluar por separado configurar almacenamiento aislado de config en NVMe, como
el perfil habitual, manteniendo temporales K:; no cambiar el perfil habitual.
No hace falta más dump genérico de este estado. Código sin cambios, sin nuevo
binario ni CI repetida; aceptación pendiente. No iniciar toda la persistencia async.

**F2-RESIZE-FIX COMPLETADO TÉCNICO:** contrato e implementación autorizados por
Miguel el 11-12-2026. Fuente `6b9f4df`; CI `48680454122` PASS, símbolos y paquete
completo verificados. Crecimiento normal fuera de recepción, datos retenidos hasta
admisión segura y errores mediante la ruta existente. Preasignación completa
opcional y sparse conservan sus rutas; no hay aceptación HDD todavía.

**F2-DUMP COMPLETADO:** Miguel precisa descargas detenidas brevemente y aporta
segundo dump. Esta captura sí encuentra GUI en SetEndOfFile dentro de recepción
de paquetes: ampliación de 184.320 bytes; duración final desconocida. Payload
18,82 MiB, guarda abierta, sync periódica inactiva y sin errores. Primera captura:
acumulación de miles de escrituras, GUI en GetMessage. Son procesos distintos.
Informes `docs/HDD_DUMP_20261211.md` y `docs/HDD_DUMP2_20261211.md`.
No hace falta más captura genérica para localizar esta ruta. Código sin cambios;
candidato no aceptado. Dumps y logs completos privados, fuera de GitHub.

**F2-SYNC-CANDIDATE COMPLETADO TÉCNICO:** fuente `1fc6257`, CI `48034932883`
PASS (compilación, test nativo, TLS, arranque/cierre y perfil conflictivo).
Sync periódica fuera de GUI, guarda de admisión payload 128/64 MiB y modo portable.
Paquete completo con recursos oficiales, símbolos emparejados y fuentes GPL;
CRC y hashes verificados. Las pruebas automáticas no usaron K: ni descargas habituales.
El ensayo real de Miguel comunica persistencia del problema; no se acepta el
candidato. Otras rutas de disco continúan siendo síncronas. Análisis en F2-DUMP.

Relevo anterior: **F1-REPRO — PREPARADO, PENDIENTE DEL HDD DE MIGUEL:** reproducir el bloqueo con
datos sintéticos y configuración aislada; obtener una primera captura y analizarla
antes de repetir comparaciones. Procedimiento en `docs/HDD_REPRO.md`. Es el límite
de la autonomía autorizada el 08-12-2026; no se ha usado su HDD ni su perfil habitual.
F1-SMOKE COMPLETADO TÉCNICO: CI `47974082220`, tests `473542d`, aplicaciones
exactas de `ac1a688`. TLS 33/33; tres arranques/cierres normales, 36 respuestas
WM_NULL sin timeout en reposo y rutas aisladas comprobadas. No acredita carga HDD.
F0-BUILD está COMPLETADO TÉCNICAMENTE: CI `47963037917`, fuente `ac1a688`, ambas
variantes x64 Release con PDB emparejados. Tag y ZIP oficial intactos. Relevo y
hashes en `docs/BUILD_ARTIFACTS.md`; el PASS de compilación no es aceptación real.

## Estado a 11 de diciembre de 2026

| Bloque | Estado | Resultado / dependencia |
|---|---|---|
| F0-BASE | COMPLETADO | Tag, rama de desarrollo y binario oficial independiente conservados |
| F0-BUILD | COMPLETADO TÉCNICO | CI verde, seis dependencias fijadas, puente TLS y EXE/PDB de ambas variantes |
| F1-STATIC | COMPLETADO focalizado | Cadena GUI, IOCP, persistencia, hashes y caché; comparación 0.60d/0.70a/0.70b/0.72a |
| F1-INSTRUMENT | INTEGRADO Y COMPILADO | Registrador nativo probado y símbolos presentes; funcionamiento/medidas reales pendientes |
| F1-SMOKE | COMPLETADO TÉCNICO | TLS funcional y referencia/candidato off/on en runner efímero, sin descargas |
| F1-REPRO | PREPARADO, REQUIERE HDD DE MIGUEL | Primera captura sintética HDD; NVMe/comparaciones adicionales según evidencia |
| F2-FIX | CANDIDATO NO ACEPTADO EN HDD | Persistencia comunicada; dump analizado, síntoma exacto por precisar |
| F3-OPTIMIZE | PROPUESTO | Agrupación, límites y control de flujo según medidas |
| F4-ACCEPT | PENDIENTE | Matriz completa, sin umbrales acreditados todavía |

El fork `Cacheirez/eMule` quedó creado durante la sesión. El commit de implementación
`0ed9c16` está publicado en la [PR #1](https://github.com/Cacheirez/eMule/pull/1),
abierta en borrador y sin fusionar. Base de la PR: **`v0.72a`**, SHA `ac3d52e`;
`master` del fork apunta a una versión anterior (`88a8c8f`) y permanece intacta.
La copia de trabajo aislada conserva los cambios y evidencia local; no se ha
modificado el checkout de OpenFodder ni el clon del usuario.

## Próximos pasos ordenados

1. **F2-METADATA-CONTRACT — RECOMENDADO:** acotar snapshot y transacción `.part.met`,
   creación inicial, errores, cancelación, cierre y recuperación fuera de GUI.
   Dependencia: dump 8 ya analizado. No requiere más captura de esta espera.
2. **F2-METADATA-FIX — PROPUESTO TRAS EL CONTRATO:** implementación y pruebas
   focalizadas antes de otro binario; conservar commit/reemplazo/backup y formatos.
   No se autoriza por esta hoja de ruta toda la persistencia INI/metadatos del cliente.
3. **F2-STORAGE — PROPUESTO, SEPARADO:** revisión no destructiva de K:/camino USB y
   reintentos; contadores CIM no disponibles. No instalar herramientas ni cambiar
   drivers, timeouts o conexiones automáticamente. Una medida de hardware no equivale
   a corregir el bloqueo GUI, ni el límite 32 prueba salud del disco.
4. **F4-ACCEPT — PROPUESTO:** ampliar errores reales, integridad/reanudación y redes
   antes de una aceptación general. No iniciar automáticamente esa matriz extensa.

Siguiente acción única recomendada: contrato F2-METADATA-CONTRACT. El ensayo
identificado y el análisis del dump 8 están completados; falta definir el cambio
de persistencia antes de implementarlo. No hay otra prueba humana pendiente ahora.
PR #1 sigue en borrador, sin fusionar. No declarar resuelto el bloqueo todavía.
