# Plan y control operativo

## Siguiente tarea única

**F2-HDD — PENDIENTE DE MIGUEL:** probar el cliente completo portable
`evidence/eMule-Prueba-HDD-1fc6257.zip` en el WD Elements K:, siguiendo
`docs/HDD_REPRO.md`. Cerrar eMule habitual, extraer la carpeta nueva en K: y abrir
INICIAR_PRUEBA.cmd; usar descargas nuevas, sin mover K:\emule\temp.

**F2-SYNC-CANDIDATE COMPLETADO TÉCNICO:** fuente `1fc6257`, CI `48034932883`
PASS (compilación, test nativo, TLS, arranque/cierre y perfil conflictivo).
Sync periódica fuera de GUI, guarda de admisión payload 128/64 MiB y modo portable.
Paquete completo con recursos oficiales, símbolos emparejados y fuentes GPL;
CRC y hashes verificados. No se ha ejecutado en K: ni alterado descargas habituales.
El origen exacto del bloqueo y su resolución siguen pendientes del ensayo real;
otras rutas de disco continúan siendo síncronas. Detener trabajo hasta ese resultado.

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

## Estado a 8 de diciembre de 2026

| Bloque | Estado | Resultado / dependencia |
|---|---|---|
| F0-BASE | COMPLETADO | Tag, rama de desarrollo y binario oficial independiente conservados |
| F0-BUILD | COMPLETADO TÉCNICO | CI verde, seis dependencias fijadas, puente TLS y EXE/PDB de ambas variantes |
| F1-STATIC | COMPLETADO focalizado | Cadena GUI, IOCP, persistencia, hashes y caché; comparación 0.60d/0.70a/0.70b/0.72a |
| F1-INSTRUMENT | INTEGRADO Y COMPILADO | Registrador nativo probado y símbolos presentes; funcionamiento/medidas reales pendientes |
| F1-SMOKE | COMPLETADO TÉCNICO | TLS funcional y referencia/candidato off/on en runner efímero, sin descargas |
| F1-REPRO | PREPARADO, REQUIERE HDD DE MIGUEL | Primera captura sintética HDD; NVMe/comparaciones adicionales según evidencia |
| F2-FIX | CANDIDATO COMPLETADO TÉCNICO | CI propia PASS; cliente portable completo; HDD y aceptación pendientes |
| F3-OPTIMIZE | PROPUESTO | Agrupación, límites y control de flujo según medidas |
| F4-ACCEPT | PENDIENTE | Matriz completa, sin umbrales acreditados todavía |

El fork `Cacheirez/eMule` quedó creado durante la sesión. El commit de implementación
`0ed9c16` está publicado en la [PR #1](https://github.com/Cacheirez/eMule/pull/1),
abierta en borrador y sin fusionar. Base de la PR: **`v0.72a`**, SHA `ac3d52e`;
`master` del fork apunta a una versión anterior (`88a8c8f`) y permanece intacta.
La copia de trabajo aislada conserva los cambios y evidencia local; no se ha
modificado el checkout de OpenFodder ni el clon del usuario.

## Próximos pasos ordenados

1. **F2-HDD — AUTORIZADO, REQUIERE MIGUEL:** varias descargas nuevas con carga
   parecida a la del bloqueo. Resultado: respuesta de ventana, progreso y finalización.
   Depende únicamente de extraer el paquete y probar el WD; no exige otra cuenta.
2. **F2-ANALYSIS — AUTORIZADO TRAS EL RESULTADO:** valorar el comportamiento;
   si persiste el bloqueo, preparar una captura focalizada con los símbolos incluidos.
   Resultado: siguiente cuello confirmado, sin repetir validaciones ya válidas.
3. **F2-NEXT — PROPUESTO SEGÚN EVIDENCIA:** corregir otra ruta únicamente si el
   ensayo lo justifica. Dependencia: resultado real y revisión del alcance concreto.
4. **F4-ACCEPT — PROPUESTO:** ampliar a integridad, reanudación, errores y redes
   antes de una aceptación general. No iniciar automáticamente esa matriz extensa.

Siguiente acción única: prueba F2-HDD de Miguel. Es el límite de la autonomía actual.
No hace falta nueva autorización para preparar el candidato: ya está entregable.
PR #1 sigue en borrador, sin fusionar. No declarar resuelto el bloqueo todavía.
