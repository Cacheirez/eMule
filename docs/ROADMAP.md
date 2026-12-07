# Plan y control operativo

## Siguiente tarea única

**F0-BUILD — BLOQUEADO por entorno/dependencias:** restaurar y fijar las seis
bibliotecas externas y disponer de MFC/v141_xp para producir la referencia x64
Release con PDB. No dar por reproducible la compilación hasta registrar versiones,
hashes y una ejecución completa. No repetir MSBuild con el mismo entorno.

## Estado a 7 de diciembre de 2026

| Bloque | Estado | Resultado / dependencia |
|---|---|---|
| F0-BASE | COMPLETADO local | Etiqueta 0.72a y rama de desarrollo; original intacto |
| F0-BUILD | BLOQUEADO | MSB3202; seis proyectos externos ausentes, MFC/v141_xp ausentes |
| F1-STATIC | COMPLETADO focalizado | Cadena GUI, IOCP, persistencia, hashes y caché; comparación 0.60d/0.70a/0.70b/0.72a |
| F1-INSTRUMENT | PARCIAL | Registrador nativo probado; integración MFC pendiente de F0-BUILD |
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

1. **F0-BUILD — AUTORIZADO:** fijar origen/revisión/licencia de dependencias y compilar
   base e instrumentación con el mismo toolchain; instalación de componentes requiere
   intervención del usuario. Resultado: EXE/PDB coincidentes y manifiesto de hashes.
2. **F1-REPRO — AUTORIZADO:** una descarga y luego varias en HDD/NVMe, con mismas
   opciones/datos y capturas. Resultado: pila del bloqueo y tiempos correlacionados.
3. **F1-CLOSE — AUTORIZADO:** completar medición de memoria, cola y latencia de entrada,
   cuantificar coste del diagnóstico y clasificar las causas. Depende de 1–2.
4. **F2-FIX — PROPUESTO:** diseñar la corrección mínima del cuello confirmado y revisar
   garantías de persistencia/cierre antes de implementarla.

La primera sesión deja preparación y diagnóstico parciales por restricciones reales;
no declara las fases 0–1 terminadas ni abre la fase 2.
