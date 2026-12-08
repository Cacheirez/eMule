# Pruebas y estado — 8 de diciembre de 2026

Base intacta: `ac3d52eafd88e9f6d9e0c2204c6dbead18db750b`.
Rama: `modernization/async-download-io`; [PR #1](https://github.com/Cacheirez/eMule/pull/1)
en borrador, sin fusionar y contra `v0.72a`.

**Fase 0 completada técnicamente; fase 1 parcial.** Se ha alcanzado la parada
solicitada antes de la primera prueba real de eMule.

## Resultado vigente

[CI 47963037917](https://github.com/Cacheirez/eMule/actions/runs/47963037917): PASS
sobre `ac1a688`, 13 min 5 s. Imagen Windows-2022 `20261129.381.1`, MSVC
19.16.27054, v141_xp, SDK 10.0.26100.0, Python 3.12.10. No ejecuta eMule.

| Comprobación | Resultado | Límite / evidencia |
|---|---|---|
| Seis dependencias fijadas | PASS de identidad y compilación | Commits/SHA-256 y cuatro submódulos TLS en el lock |
| Referencia reconstruida y candidato Release x64 | PASS de compilación | EXE y PDB de ambos; misma configuración y puente TLS |
| Identidad EXE/PDB | PASS estático | PE32+ x64; GUID/age de CodeView coinciden con el stream de información del PDB |
| Símbolos de instrumentación | PASS estático | Namespace diagnóstico en el PDB candidato; ausente del reconstruido |
| Paquete de diagnóstico | PASS de integridad | CRC, SHA-256 de cuatro binarios y once archivos de fuentes; licencias conservadas |
| ZIP oficial independiente | PASS de identidad | SHA-256 contrastado; conservado sin ejecutar |
| Registrador nativo aislado | PASS | MSVC 14.44, C++14, /W4 /WX /O2 /Zi /DEBUG; cuatro productores × 20000 eventos, wrap, descarte de ranura ocupada, excepciones, estado compartido y LastError |
| Registrador desactivado | PASS aislado | Cero eventos y LastError conservado |
| Contador de payload | PASS aislado | Alta/baja de 4096 bytes; integración/métrica real pendientes |
| Decodificador | PASS aislado | 8192 muestras; ordenación, exclusión de ranura ocupada y rechazo de longitud/tipo inválidos |
| Generador sintético | PASS aislado | Dos archivos de 1 MiB, SHA-256 independiente, directorio existente rechazado |
| Sonda GUI | PASS de sintaxis | Sin medición de ventana real |
| Puente TLS Windows | PASS de compilación | Sintaxis y PCH comprobados localmente; integrado y enlazado en CI; Unicode/PEM/DER/errores funcionales pendientes |
| Rendimiento, latencia y memoria HDD/NVMe | PENDIENTE | No hay medidas de descarga ni aceptación de umbrales |
| MD4/AICH/ICH, .part/.met y eD2k/Kad | PENDIENTE de regresión dinámica | Algoritmos y protocolos no se modifican por este bloque |
| Disco lleno/error/desconexión/cancelación/cierre/recuperación | PENDIENTE | Sin pruebas sobre almacenamiento ni descargas reales |

Hashes, tamaños, PDB GUID y recuperación: [BUILD_ARTIFACTS.md](BUILD_ARTIFACTS.md).
El anillo ocupa 720896 bytes más contadores. El test nativo observó QPC 10000000 Hz;
no suponer esa frecuencia en otros equipos. La colisión del test se forzó una vez.

## Historial mínimo de bloqueos resueltos

| Evidencia | Observado | Resolución |
|---|---|---|
| Build local inicial | MSB3202, proyectos externos ausentes | Fuentes fijadas y receta propia de bibliotecas; aplicación original exportada del tag |
| Installer local | Exit 5007, quiet/passive sin elevación | No se repite ni se elude UAC; compilación realizada en runner CI |
| Restauración local TLS | WinError 5 al seguir enlace de ejemplos | Árbol parcial preservado; copia posterior conserva enlaces; restauración limpia en CI PASS |
| CI 47904514921 / 1eb2494 | Fuentes TLS generadas ausentes | GEN_FILES=ON y generadores upstream en venv |
| CI 47904739442 / 13b0a66 | Receta atrasada | Cancelada para no repetir fallo conocido |
| CI 47906328530 / d81646e | id3lib macroizaba `for` | Retirado CXX_HAS_BUGGY_FOR_LOOPS; xkeycheck/asserts permanecen activos |
| CI 47908535045 / 45db480 | Localización de tfpsacrypto.lib | TARGET_FILE de CMake sustituye búsquedas por nombre |
| CI 47910647252 / ab97d16 | Tres errores de API TLS en el tag original | Puente de rutas Unicode y declaración exacta del SHA-1 existente; tag sin modificar |

El entorno local sigue sin MFC/v141_xp por falta de elevación; esto no impide
recuperar la compilación validada en CI. Logs, ZIP y resultados generados se
conservan localmente e ignorados. La referencia reconstruida incluye el puerto
de dependencias: no se presenta como binario oficial ni equivalencia funcional.

**No se ha arrancado ninguna versión de eMule.** No se ha confirmado la causa de
la congelación, respuesta <100 ms, ausencia de pausas >500 ms, igualdad de
throughput ni ausencia de corrupción. Compilación y pruebas aisladas no acreditan
aceptación real. La siguiente tarea única está en ROADMAP.md y requiere autorizar
el primer arranque/prueba funcional en entorno aislado.
