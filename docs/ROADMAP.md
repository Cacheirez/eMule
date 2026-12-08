# Plan y control operativo

## Siguiente tarea única

**F1-SMOKE — EN CURSO, AUTORIZADO EL 08-12-2026:** preparar un perfil/VM
aislado y comprobar primer arranque, rutas de configuración/Temp/Incoming y el
puente TLS con archivos sintéticos Unicode/PEM/DER/errores. Miguel autoriza las
pruebas técnicas autónomas hasta necesitar reproducción con su HDD. Ejecutar el
smoke en runner Windows efímero, red bloqueada, sin perfil ni descargas reales.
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
| F1-SMOKE | EN CURSO, AUTORIZADO | Primer arranque aislado y pruebas funcionales del puente TLS |
| F1-REPRO | PENDIENTE | Capturas sintéticas HDD/NVMe y medición real; depende de binarios comparables |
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

1. **F1-SMOKE — AUTORIZADO:** primer arranque y puente TLS con fixtures
   públicos/sintéticos en entorno aislado. Resultado: rutas verificadas, parseo y
   errores comprobados. Depende de preparar ese entorno, sin datos reales.
2. **F1-REPRO — PREPARACIÓN AUTORIZADA, REQUIERE HDD DE MIGUEL:** descarga única y múltiple
   en HDD/NVMe. Comparar oficial, referencia reconstruida y candidato; obtener pilas,
   latencia, memoria y throughput. Depende del smoke y almacenamiento de prueba.
3. **F1-CLOSE — AUTORIZADO PARA ANÁLISIS:** clasificar causas y coste del diagnóstico
   usando evidencia real. Depende de las capturas; no inventar resultados.
4. **F2-FIX — PROPUESTO:** diseñar la corrección mínima del cuello confirmado y revisar
   garantías de persistencia/cierre antes de implementarla.

Autorización ampliada del 08-12-2026: avanzar con pruebas técnicas aisladas hasta
necesitar reproducir la versión con el HDD de Miguel. Fase 0
cerrada técnicamente; fase 1 en curso. No se ha
confirmado la causa ni corregido todavía la congelación. PR #1 en borrador, sin fusionar.
