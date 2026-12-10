# Plan y control operativo

## Siguiente tarea única

**F2-DUMP — ANÁLISIS COMPLETADO, SÍNTOMA PENDIENTE DE PRECISAR:** el 11-12-2026
Miguel informa de que persiste el problema y aporta un dump del candidato exacto.
Interfaz en GetMessage al capturar; trabajador en WriteFile; 1.788 escrituras
pendientes en Windows, 8.196 aún en cola, payload 100,72 MiB. Sync periódica
inactiva y sin errores. Anillo recuperado: solo 0,682 s finales, sin bloqueo GUI
acreditado en ese intervalo. Informe: docs/HDD_DUMP_20261211.md.
Siguiente tarea única: aclarar si el dump coincide con ventana congelada, descargas
paradas o recuperación. Pregunta enviada a Miguel; conservar dump privado.
No se ha cambiado el código ni se da por aceptado el candidato.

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

1. **F2-DUMP-CONTEXT — REQUIERE RESPUESTA DE MIGUEL:** precisar si la captura
   coincide con ventana sin respuesta, descargas paradas o recuperación. Sin repetir
   por ahora pruebas genéricas; análisis del primer dump completado.
2. **F2-CAPTURE — CONDICIONAL, AUTORIZADO:** si la ventana no respondía pero el
   dump llegó tras recuperarse, preparar captura focalizada durante esa espera.
   Depende de la respuesta anterior, sin otra cuenta ni instalaciones innecesarias.
3. **F2-IOCP — PROPUESTO SEGÚN EVIDENCIA:** acotar escrituras en vuelo y alternar
   envíos/finalizaciones sin cambiar formatos ni garantías. La acumulación está
   comprobada; falta relacionarla con el síntoma exacto antes de definir el cambio.
4. **F4-ACCEPT — PROPUESTO:** ampliar a integridad, reanudación, errores y redes
   antes de una aceptación general. No iniciar automáticamente esa matriz extensa.

Siguiente acción única: precisar el síntoma del dump, según F2-DUMP. Es el límite de la autonomía actual.
No hace falta nueva autorización para preparar el candidato: ya está entregable.
PR #1 sigue en borrador, sin fusionar. No declarar resuelto el bloqueo todavía.
