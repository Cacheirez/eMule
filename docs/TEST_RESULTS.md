# Pruebas y estado — 7 de diciembre de 2026

Base inalterada: `ac3d52eafd88e9f6d9e0c2204c6dbead18db750b`.
Rama de trabajo: `modernization/async-download-io`. Fases 0–1 parciales.
Implementación publicada: `0ed9c16`, [PR #1 en borrador](https://github.com/Cacheirez/eMule/pull/1)
contra `v0.72a`; sin fusionar. Se ha publicado un workflow de compilación integral; aún no hay ejecución acreditada.

| Comprobación | Resultado | Evidencia / limitación |
|---|---|---|
| Etiqueta/HEAD y versiones históricas | PASS | Referencias 0.60d, 0.70a, 0.70b, 0.72a recuperadas; análisis focalizado |
| Build original x64 Release | BLOQUEADO | MSBuild exit 1, MSB3202: seis proyectos externos ausentes; `evidence/baseline-build.log` |
| Preflight del procedimiento | PASS (detección), entorno BLOQUEADO | Exit 2; además faltan MFC y v141_xp. No se recompiló idénticamente |
| Registrador nativo x64 / MSVC 14.44 | PASS | `/std:c++14 /W4 /WX /O2 /Zi /DEBUG`, dos unidades; 4 productores × 20000 eventos, wrap, ranura ocupada descartada, excepciones, estado compartido y LastError |
| Registrador desactivado | PASS | Secuencia permanece cero, LastError conservado |
| Conteo payload | PASS aislado | Alta/baja de 4096 bytes; integración con buffers reales PENDIENTE |
| Decodificador | PASS | 8192 eventos del test; ordenación, ranura ocupada omitida, longitud/layout inválidos rechazados |
| Sonda GUI | PASS de sintaxis; medición PENDIENTE | No se ha usado contra una ventana real |
| Generador sintético | PASS | Dos archivos de 1 MiB, SHA-256 comprobado independientemente y rechazo de directorio existente |
| Python / propiedades de símbolos | PASS de sintaxis/XML | Importación real en la solución eMule PENDIENTE |
| Integración de instrumentación en eMule | PENDIENTE | No hay EXE/PDB de aplicación por el bloqueo de build |
| Rendimiento/latencia/memoria HDD–NVMe | PENDIENTE | Sin medidas de descarga ni aceptación de umbrales |
| MD4/AICH/ICH, .part/.met, eD2k/Kad | PENDIENTE | No se cambian algoritmos/protocolos; falta regresión dinámica |
| Disco lleno/error/desconexión/cancelación/cierre/recuperación | PENDIENTE | Fase 4, solo directorios/VHD/medios de prueba; no ejecutado |

El registrador ocupa 720896 bytes de anillo, más contadores. Test QPC: 10000000 Hz;
esa frecuencia es del entorno de prueba, no debe suponerse para otros equipos.
Una colisión fue forzada y descartada. Los binarios/CSV/logs quedan locales e
ignorados; `evidence/README.md` conserva la receta y resultados mínimos.

No se ha confirmado la causa de la congelación ni acreditado respuesta <100 ms,
ausencia de pausas >500 ms, igualdad de throughput o ausencia de corrupción.
La prueba del registrador no equivale a validación multihilo del motor.

## Continuación autónoma autorizada

- PASS de identidad: seis versiones fijadas y fuentes recuperadas; tar original
  de id3lib verificado por SHA-256. Submódulos TLS comprobados tras usar Git con
  soporte de rutas largas por orden. No se declara restauración local completa.
- PASS de sintaxis: scripts PowerShell nuevos, Python de restauración y lock JSON.
- BLOQUEADO local: Installer exit 5007, log de falta de elevación. No es fallo de eMule.
- PENDIENTE: compilación en Actions. Tras push y activación explícita de la política
  por API, no se ha observado aún ningún run ni workflow registrado. La política
  informa enabled=true; esto no acredita que el fork ejecute workflows.
- PRESERVADO: TLS local parcialmente restaurado; WinError 5 al seguir un enlace
  de ejemplos. Se mantiene la cabecera nativa intacta; no se borran archivos.
- NO EJECUTADO: eMule, descargas, escenarios HDD/NVMe y pruebas de fallos reales.
