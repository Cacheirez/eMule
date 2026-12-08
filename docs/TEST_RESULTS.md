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
- CI `47904514921` / `1eb2494`: instalación de componentes y restauración completa
  PASS; configuración CMake FAIL por fuentes TLS generadas ausentes. La receta
  fijaba incorrectamente `GEN_FILES=OFF`. Se corrige con generadores upstream,
  Jinja2/jsonschema en venv y bcrypt según el enlace declarado por TF-PSA-Crypto.
- CI `47904739442` / `13b0a66`: cancelado al conocer que aún usaba la receta antigua,
  para evitar repetir el fallo.
- CI `47906328530` / `d81646e`: configuración y generación TLS PASS; bibliotecas
  TLS/TF-PSA-Crypto, miniupnpc, zlib y ResizableLib compiladas con MSVC 19.16.27054.
  FAIL de id3lib: su config Win32 activaba el antiguo macro `for`. Se retira solo
  `CXX_HAS_BUGGY_FOR_LOOPS`; xkeycheck y comprobaciones de id3lib siguen activas.
- Preflight de id3lib corregido: PASS `/Zs`, MSVC local v143, C++14 y definiciones
  Win32 de la receta. No es validación v141 ni prueba funcional de etiquetas.
- CI `47908535045` / `45db480`: en curso para comprobar todas las bibliotecas y la
  aplicación con v141_xp. EXE/PDB de eMule todavía PENDIENTES.
- PRESERVADO: TLS local parcialmente restaurado; WinError 5 al seguir un enlace
  de ejemplos. Se mantiene la cabecera nativa intacta; no se borran archivos.
- NO EJECUTADO: eMule, descargas, escenarios HDD/NVMe y pruebas de fallos reales.

## Continuación del 8 de diciembre de 2026

- CI `47908535045` / `45db480`: las seis bibliotecas compilan. FAIL de receta al
  localizar tfpsacrypto.lib; se pasa a rutas TARGET_FILE generadas por CMake.
- CI `47910647252` / `ab97d16`: seis bibliotecas y bundle TLS PASS. FAIL de la
  aplicación original por tres incompatibilidades de API TLS (rutas Unicode y
  declaración SHA-1). Ningún error de la instrumentación fue todavía alcanzado.
- Preparado puente Unicode que delega en los parseadores originales y declara
  el SHA-1 ya existente. PASS de sintaxis con MSVC v143; compilación v141 y pruebas
  funcionales PENDIENTES. No se silencian warnings ni se cambia el algoritmo.
- PASS de referencia independiente: ZIP x64 oficial verificado por SHA-256,
  conservado en `evidence/reference-official`; sin ejecutar.
