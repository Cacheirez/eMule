# Plan y control operativo

## Siguiente tarea única

**PUBLICACIÓN AUTORIZADA POR MIGUEL EL 11-12-2026:** publicar el informe técnico y
su relevo; nunca dumps, capturas ni datos de descargas. La autorización expresa
resuelve el rechazo anterior de auto-review. Se conservan originales y logs en local.

**F2-IO32-HDD — PENDIENTE DE ENSAYO IDENTIFICADO:** el dump 7 aportado por Miguel
es de `1fc6257`, ejecutado desde K:\eMule-Prueba, con GUI en SetLength durante
recepción. El proceso observado después seguía siendo ese cliente antiguo. No
contiene crecimiento async ni límite 32; no atribuir este dump a IO32.
Se han comprobado por SHA los tres EXE instalados: IO32 `6990c84` está correcto en
`K:\eMule-Prueba-IO32`. Siguiente tarea única: Miguel cierra el antiguo y abre
`K:\eMule-Prueba-IO32\INICIAR_PRUEBA.cmd`, sin descarga nueva ni mover temporales.
Después, ensayo/dump del proceso correcto. Informe `docs/HDD_DUMP7_IDENTITY.md`.
Sin cambios de código ni CI repetida; ninguna prueba automática sobre descargas K:.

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

1. **F2-IO32-HDD — AUTORIZADO, REQUIERE MIGUEL:** carga comparable en el HDD K:;
   observar pausas, respuesta, finalización y cierre de Preferencias. Depende de
   extraer y abrir el cliente nuevo; no exige otra cuenta ni mover descargas viejas.
2. **F2-IO32-RESULT — AUTORIZADO TRAS EL ENSAYO:** evaluar el resultado. Si persiste
   una espera prolongada, analizar dump nuevo con PDB nuevo y profundidad/peak IOCP.
3. **F2-CONFIG — PROPUESTO SEGÚN EVIDENCIA:** guardado INI fuera de GUI o comparación
   aislada con configuración en NVMe y temporales K:. No confundir ambas medidas
   ni modificar el perfil habitual; no iniciar toda la persistencia asíncrona.
4. **F4-ACCEPT — PROPUESTO:** ampliar errores reales, integridad/reanudación y redes
   antes de una aceptación general. No iniciar automáticamente esa matriz extensa.

Siguiente acción única: prueba F2-IO32-HDD de Miguel. No se requiere autorización
adicional para el candidato ya preparado. Detener ejecución hasta ese resultado.
PR #1 sigue en borrador, sin fusionar. No declarar resuelto el bloqueo todavía.
