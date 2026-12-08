# Artefactos y relevo — 8 de diciembre de 2026

## Resultado técnico

[CI 47963037917](https://github.com/Cacheirez/eMule/actions/runs/47963037917): PASS,
13 min 5 s. Fuentes compiladas: `ac1a68858aa071cd0bfecd9f62fff37da3a47f99`.
Windows-2022 imagen `20261129.381.1`, MSVC `19.16.27054`, v141_xp,
SDK `10.0.26100.0`, Python `3.12.10`, x64 Release `/MT` y símbolos.
La compilación original no ejecutó las aplicaciones. Después, ambas se han
ejecutado en el smoke aislado PASS `47974082220`, tests `473542d`.
La referencia oficial binaria y el tag se mantienen independientes e intactos.

| Variante | EXE bytes | SHA-256 del EXE |
|---|---:|---|
| Reconstruida | 9439744 | `e48294a31e6f5554fb6d5b7268ca0d805ce410a50ed02996e5ed8e5b5436150e` |
| Candidato | 9449472 | `797dbfd77ccde5b1841a23662e4a077deaa9ed8623147fd6740c392bbcd18b09` |

PDB reconstruido: 56569856 bytes,
SHA-256 `ecc696dec7ce127a7659c63fda1ab59fd4b0d2355ff46c455ac74965267cc3da`,
GUID `0ff0eca7-4683-4374-83c7-5bf0ff5b1b0d`, age 1.

PDB candidato: 56586240 bytes,
SHA-256 `75ecdb07cbb5ac817f0c026a33ab48f9249cf80fa04d2746a8911249a49d1c7f`,
GUID `f3e89260-06b1-47ca-8df6-8719317d669a`, age 1.
Los GUID/age de CodeView en los EXE coinciden con los de sus PDB. El namespace
diagnóstico aparece en el PDB candidato y no en el reconstruido. No se ha
probado todavía la extracción en WinDbg durante la ejecución de eMule.

## Recuperación de resultados

Artefactos del run (retención siete días): `windows-build-evidence` y
`untested-windows-x64-baseline-candidate`. Descargados y preservados localmente.

Paquete local: `evidence/emule-diagnostico-x64-ac1a688.zip`, 66926533 bytes.
SHA-256 `16981090a956b0ed20821fe5d9d79be036bfb59eec5e0b3f4ae81634a7b69814`.
Contiene ambos EXE/PDB, avisos/licencias, manifiesto y 11 archivos de fuentes
completas del tag/candidato, bibliotecas y submódulos, sin historias .git ni datos
del usuario. El framework TLS del mismo SHA se usa en los dos puntos del árbol.
Las configuraciones y el puerto se reconstruyen con los scripts del commit exacto.
CRC de todo el ZIP y SHA-256 de binarios/archivos de fuentes comprobados.

Paquete actualizado para HDD: `evidence/emule-diagnostico-x64-hdd.zip`,
70567122 bytes, SHA-256
`ebb2ce48b9424ab71617fad15a5258249f5979f797ba1d38882bd965b6fd2e96`.
Contiene exactamente los mismos cuatro binarios verificados, 12 archivos de
fuentes (añade los tests `473542d`), licencias, evidencia runtime y guía HDD.
CRC de todo el ZIP, cuatro hashes de binarios y 12 hashes de fuentes PASS.
Se conserva en `evidence/delivery-hdd-47974082220`; verificación en
`evidence/delivery-hdd-verification.json`. No se publica como release.

ZIP oficial independiente: `evidence/reference-official/eMule0.72a_x64.zip`,
SHA-256 `8035b94e90e07510e73d64d25b290b2e1429bbbb887709b06ad4268a80777d0e`.
EXE contenido, inspeccionado sin ejecutar:
SHA-256 `8c25c5f3e509d399304cf6c3f5cf1ed7c490c622d6d3a75c9097edbf88fee848`.

## Continuación autorizada

F0-BUILD completado. El 08-12-2026 Miguel autoriza continuar autónomamente con
F1-SMOKE: entorno aislado, configuración/rutas comprobadas y fixtures TLS sintéticos.
F1-SMOKE completado: CI `47974082220`, tests `473542d`, 33 comprobaciones TLS,
referencia/candidato off/on con arranque, 36 WM_NULL sin timeout en reposo, cierre
con código 0 y rutas aisladas verificadas. Datos y límites en TEST_RESULTS.md.
Siguiente: primera reproducción con el HDD de Miguel según HDD_REPRO.md y análisis
de la captura antes de repetir matrices. No hay PASS bajo carga, integridad de
descargas ni reanudación; extracción del anillo desde un dump aún pendiente.

Código publicado en `modernization/async-download-io`, PR #1 en borrador y sin
fusionar. Logs, ZIP y resultados generados quedan locales/ignorados; no hay código
pendiente de publicar. No hace falta repetir esta compilación por cambios solo de
documentación. Escalado: NO. Nuevo hilo: no necesario; este relevo permite continuar.
