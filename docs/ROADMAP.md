# Plan y control operativo

## Siguiente tarea única

**F2-SYNC-CANDIDATE — EN CURSO, AUTORIZADO EL 08-12-2026:** preparar una primera
corrección acotada de sincronización periódica fuera de GUI, con recursos acotados,
propiedad independiente del archivo y errores conservados. Después, modo portable
de prueba sin otra cuenta Windows y ejecutable completo compilado/comprobado.
Miguel indica HDD K: y rutas habituales K:\emule / K:\emule\temp; no usarlas para
pruebas automáticas ni migrar datos. Preparar subdirectorios nuevos exclusivos.
La sincronización GUI está confirmada en código; no se ha probado que sea la única
causa del bloqueo. La reproducción HDD sigue pendiente y validará el candidato.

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
| F2-FIX | PROPUESTO | Primera barrera de sincronización asíncrona si las mediciones lo justifican |
| F3-OPTIMIZE | PROPUESTO | Agrupación, límites y control de flujo según medidas |
| F4-ACCEPT | PENDIENTE | Matriz completa, sin umbrales acreditados todavía |

El fork `Cacheirez/eMule` quedó creado durante la sesión. El commit de implementación
`0ed9c16` está publicado en la [PR #1](https://github.com/Cacheirez/eMule/pull/1),
abierta en borrador y sin fusionar. Base de la PR: **`v0.72a`**, SHA `ac3d52e`;
`master` del fork apunta a una versión anterior (`88a8c8f`) y permanece intacta.
La copia de trabajo aislada conserva los cambios y evidencia local; no se ha
modificado el checkout de OpenFodder ni el clon del usuario.

## Próximos pasos ordenados

1. **F1-REPRO — REQUIERE HDD DE MIGUEL:** primera descarga sintética única y múltiple
   y captura del bloqueo. Depende de perfil de pruebas, fuente suficiente y HDD.
   Comparar NVMe/otras variantes solo si hace falta tras examinar esa captura.
2. **F1-CLOSE — AUTORIZADO PARA ANÁLISIS:** clasificar causas y coste del diagnóstico
   usando evidencia real. Depende de las capturas; no inventar resultados.
3. **F2-FIX — PROPUESTO:** diseñar la corrección mínima del cuello confirmado y revisar
   garantías de persistencia/cierre antes de implementarla.

Autorización ampliada del 08-12-2026: avanzar con pruebas técnicas aisladas hasta
necesitar reproducir la versión con el HDD de Miguel. Fase 0
cerrada técnicamente; fase 1 pendiente de la reproducción HDD del usuario. No se ha
confirmado la causa ni corregido todavía la congelación. PR #1 en borrador, sin fusionar.
