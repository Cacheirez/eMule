# Plan y control operativo

## Siguiente tarea única

**F2-RESIZE-FIX — EN CURSO, AUTORIZADO POR MIGUEL EL 11-12-2026:** trasladar la
ampliación normal fuera de recepción/GUI, conservar errores/integridad/cierre,
validar y preparar otro cliente completo para HDD. Contrato delimitado en
`docs/ASYNC_GROWTH_CANDIDATE.md`. Helper e integración implementados; suites nativas
locales PASS en `evidence/build/async-growth02`. Siguiente tarea única: compilación
integral y smoke propios de este código; después verificar símbolos y empaquetar.
No ejecutar el cliente en K: ni sustituir el paquete/directorios anteriores.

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

1. **F2-RESIZE-VALIDATE — AUTORIZADO, EN CURSO:** build completo, test nativo v141
   y smoke de aislamiento. Contrato y prueba local completados. No repetir pruebas
   válidas sin cambios; atender solo fallos reales de este bloque.
2. **F2-RESIZE-PACKAGE — AUTORIZADO TRAS PASS:** verificar EXE/PDB y preparar otra
   carpeta portable completa, con recursos, fuentes y rollback independiente.
3. **F2-HDD-RETEST — REQUIERE MIGUEL TRAS NUEVO CANDIDATO:** repetir carga comparable
   únicamente cuando haya un binario nuevo comprobado; observar pausas y finalización.
4. **F4-ACCEPT — PROPUESTO:** ampliar a integridad, reanudación, errores y redes
   antes de una aceptación general. No iniciar automáticamente esa matriz extensa.

Siguiente acción única: validación integral propia de F2-RESIZE-FIX.
No hace falta nueva autorización para validar y empaquetar el candidato.
PR #1 sigue en borrador, sin fusionar. No declarar resuelto el bloqueo todavía.
