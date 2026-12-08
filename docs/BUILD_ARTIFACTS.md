# Artefactos y relevo — 8 de diciembre de 2026

## Resultado técnico

[CI 47963037917](https://github.com/Cacheirez/eMule/actions/runs/47963037917): PASS,
13 min 5 s. Fuentes compiladas: `ac1a68858aa071cd0bfecd9f62fff37da3a47f99`.
Windows-2022 imagen `20261129.381.1`, MSVC `19.16.27054`, v141_xp,
SDK `10.0.26100.0`, Python `3.12.10`, x64 Release `/MT` y símbolos.
Se han compilado referencia reconstruida y candidato sin ejecutar ninguno.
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

ZIP oficial independiente: `evidence/reference-official/eMule0.72a_x64.zip`,
SHA-256 `8035b94e90e07510e73d64d25b290b2e1429bbbb887709b06ad4268a80777d0e`.
EXE contenido, inspeccionado sin ejecutar:
SHA-256 `8c25c5f3e509d399304cf6c3f5cf1ed7c490c622d6d3a75c9097edbf88fee848`.

## Límite alcanzado

F0-BUILD completado. F1-SMOKE requiere autorización para la primera prueba real:
entorno aislado, configuración/rutas comprobadas y fixtures TLS sintéticos.
Después: comparativa HDD/NVMe, diagnóstico causal y primera corrección guiada por
evidencia. No hay PASS de latencia, integridad, reanudación ni rendimiento real;
la instrumentación y el puente TLS aún requieren pruebas funcionales.

Código publicado en `modernization/async-download-io`, PR #1 en borrador y sin
fusionar. Logs, ZIP y resultados generados quedan locales/ignorados; no hay código
pendiente de publicar. No hace falta repetir esta compilación por cambios solo de
documentación. Escalado: NO. Nuevo hilo: no necesario; este relevo permite continuar.
