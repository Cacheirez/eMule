# Compilación x64 de referencia y diagnóstico

## Candidato de tamaño x64 comprobado

[CI 48986401284](https://github.com/Cacheirez/eMule/actions/runs/48986401284): **PASS**, fuente `3024ad1ea4b3211ae8838964674a385d0f3c1612`.
Cinco suites nativas v141 (sync/payload, crecimiento, IOCP32, metadata y tamaño),
build completo referencia/candidato x64 Release y 33 comprobaciones TLS PASS.
Tres modos baseline/candidate-off/on y 36 respuestas WM_NULL sin timeout en reposo;
creación/backup/recarga de metadata por el cliente real, con cierre normal.
Una tercera ejecución del candidato carga un fixture completo de 64 KiB de ceros:
hash real, validación final, traslado a Incoming, temporales vacíos y SHA-256
`de2f256064a0af797747c2b97505dc0b9f3df0de4f489eac731c23ae9ca9cc31` conservado. 7 respuestas durante ese recorrido
y cierre con código 0. No representa una transferencia de red real.
Perfil conflictivo, registro, asociaciones y autostart simulados preservados.
Red bloqueada; ningún test automático usa K: ni las descargas habituales.

Contrato [ASYNC_EXTENT_CANDIDATE.md](ASYNC_EXTENT_CANDIDATE.md).

## Candidato metadata x64 comprobado

[CI 48822352710](https://github.com/Cacheirez/eMule/actions/runs/48822352710): **PASS**, fuente `cb36760675a3d9549788fffdfe09a1db2211e9b1`.
Cuatro suites nativas v141 (sync/payload, crecimiento, IOCP32 y metadata),
compilación referencia/candidato x64 Release y 33 comprobaciones TLS PASS.
Tres modos de arranque/cierre y 36 respuestas WM_NULL sin timeout en reposo;
el candidato crea una descarga sintética, guarda principal/backup idénticos,
cierra, vuelve a arrancar sin URI y el loader real restaura una descarga.
Segundo cierre correcto; .part de 0 bytes y formato 0xe0/hash esperados.
Perfil conflictivo, registro, asociaciones y autostart simulados preservados.
Firewall bloquea red; no hay transferencias ni prueba del HDD K:.

Contrato [ASYNC_METADATA_CANDIDATE.md](ASYNC_METADATA_CANDIDATE.md).

[CI 48769857626](https://github.com/Cacheirez/eMule/actions/runs/48769857626): **PASS**, fuente `6990c8459f403e6ba2ef72ef8c600234d8bce99d`.
Tres suites nativas v141 (sync/payload, crecimiento y pump IOCP), compilación
referencia/candidato x64 Release, TLS 33 comprobaciones; tres arranques/cierres
con código 0 y 36 respuestas WM_NULL en reposo sin timeout. Perfil conflictivo,
registro, asociaciones y autostart simulados preservados. Sin descargas/HDD real.
Contrato actual: [BOUNDED_IOCP_CANDIDATE.md](BOUNDED_IOCP_CANDIDATE.md).

## Compilaciones anteriores

[CI 48680454122](https://github.com/Cacheirez/eMule/actions/runs/48680454122): **PASS**, fuentes `6b9f4df52164fcac57221d137ee759260a13ee6c`. Compilación x64 Release referencia/candidato,
ambas suites nativas v141 (sync/payload y crecimiento), TLS 33 comprobaciones,
tres arranques/cierres con código 0 y 36 respuestas WM_NULL en reposo sin timeout.
Perfil conflictivo, registro, asociaciones y autostart simulados preservados.
No acredita comportamiento real con descargas en K:.
Contrato actual: [ASYNC_GROWTH_CANDIDATE.md](ASYNC_GROWTH_CANDIDATE.md).

## Compilaciones anteriores

Candidato HDD nuevo compilado y comprobado en CI `48034932883` (fuente `1fc6257`): sincronización periódica fuera de GUI y build
portable `EmulePortableTest=true`. Contrato en ASYNC_SYNC_CANDIDATE.md; los PASS
históricos siguientes corresponden al diagnóstico anterior. El workflow completo
prueba el helper con v141 y valida el candidato contra un perfil simulado conflictivo.

Base intacta: `eMule_v0.72a-community`, `ac3d52eafd88e9f6d9e0c2204c6dbead18db750b`.
**Compilación integral PASS** en [CI 47963037917](https://github.com/Cacheirez/eMule/actions/runs/47963037917),
fuentes `ac1a688`. Ambas variantes x64 Release generan EXE/PDB emparejados.
Smoke aislado PASS en CI `47974082220`: 33 comprobaciones TLS y referencia/candidato
off/on con arranque, 36 respuestas WM_NULL y cierre normales. Sin descargas/HDD real.

## Compatibilidad TLS requerida por el tag

La primera compilación del código original llegó a tres errores concretos: sus
llamadas de certificados/claves pasan CString Unicode a una API pública de rutas
`char*`, y el fingerprint llama `mbedtls_sha1` sin la declaración ahora privada.
La rama `win64` del mantenedor acredita una API de archivos Unicode, pero su HEAD
`84e8bec9` es anterior a TLS 4.2 y no sustituye la versión fijada.

`WindowsTlsCompat.{h,cpp}` añade sobrecargas de rutas `wchar_t*` al mismo bundle
estático, sin modificar los fuentes de eMule ni la API estrecha original. Adapta
los helpers de archivo upstream con `_wfopen`, sin conversión ANSI; mantiene
desactivado el buffering de secretos, la distinción PEM/DER y el borrado del buffer.
El parseo sigue en las funciones upstream. Se declara la implementación SHA-1
existente; su firma se contrasta al compilar contra la cabecera privada de la
versión fijada. No se sustituye el algoritmo ni se elimina una comprobación.

El header se inyecta por propiedades MSBuild a ambas variantes. Esta es una
**referencia reconstruida con un puerto de dependencias**, no una reproducción
bit a bit del binario oficial. El puente supera las pruebas aisladas de
Unicode/PEM/DER/errores contra la API original sobre los mismos archivos sintéticos.
No acredita equivalencia funcional completa ni rendimiento bajo carga.
El ZIP x64 oficial se conserva separadamente, sin ejecutar, con SHA-256
`8035b94e90e07510e73d64d25b290b2e1429bbbb887709b06ad4268a80777d0e`,
para mantener una referencia binaria independiente para las comparativas reales.

## Fuentes verificadas

El archivo oficial `eMule0.72a-Sources.zip` tiene SHA-256
`7457d2b9b11c7800b79f29579854492ab04888ec55c37d78494cf7900f100f9a`.
Su readme especifica las versiones siguientes. `emule.vcxproj`, `PartFile.cpp`,
`PartFileWriteThread.cpp` y `Version.h` coinciden con el tag tras normalizar CRLF.
El proyecto x64 usa `v141_xp` y MFC estático aunque el readme mencione VS 2026.

| Biblioteca | Versión | Identidad fijada |
|---|---|---|
| Crypto++ | 8.9.0 | `843d74c7c97f9e19a615b8ff3c0ca06599ca501b` |
| id3lib | 3.8.3 | tar SHA-256 `2749cc3c0cd7280b299518b1ddf5a5bcfe2d1100614519b68702230e26c7d079` |
| Mbed TLS | 4.2.0 | `ece41aa84d7879d7e55c59e955a5884b541f7f3b` |
| miniupnpc | 2.3.3 | `bf4215a7574f88aa55859db9db00e3ae58cf42d6` |
| ResizableLib | 1.5.3 | `339ef7bac4928e9ccd8a530948cb7a4b6887d731` |
| zlib | 1.3.2 | `da607da739fa6047df13e66a2af6b8bec7c2a498` |

`tools/dependencies.lock.json` contiene URLs, licencias y commits de los cuatro
submódulos TLS. La copia de id3lib servida por Debian coincide con el SHA-256 del
original también publicado por Homebrew. Las respuestas HTML de SourceForge se
rechazaron sin extraerlas; no se adoptó una versión diferente.

Estas versiones documentadas no acreditan por sí solas el build del mantenedor.
Los proyectos de biblioteca esperados por la solución no vienen todos con las
fuentes. Se conserva Crypto++ con su proyecto y se usan CMake upstream/adaptadores
pequeños para las otras bibliotecas. El mismo conjunto debe enlazar base y candidato.
En la config Win32 de id3lib solo se retira `CXX_HAS_BUGGY_FOR_LOOPS`, ajuste para
compiladores antiguos que redefine `for`; MSVC v141 ya tiene el alcance estándar.
No se permite macroizar palabras clave ni se desactivan xkeycheck/asserts.

## Preparación y compilación (verificada en CI)

Desde un checkout nuevo de la rama:

```powershell
# Requiere administrador solo si faltan componentes. No reinicia Windows.
./tools/Install-BuildPrerequisites.ps1
python tools/Restore-Dependencies.py
./tools/Build-Release.ps1 -VerifyOnly
./tools/Build-Release.ps1
```

Requisitos: VS 2022, CMake (el de VS sirve), Python >=3.12, Git, SDK 10.0.26100,
v141 x64/x86, ATL/MFC v141 y soporte XP. El script instala únicamente componentes
que faltan, con identificadores oficiales, y se detiene si no está elevado o si
el instalador requiere reinicio. No cambia políticas ni elude UAC.

Restauración: los repositorios se descargan a `evidence/dependency-pins`, se
comprueba el commit, y solo se copian a destinos nuevos/controlados. No se pisan
carpetas desconocidas. `mbedtls/threading_alt.h` permanece exactamente como está
versionado (SHA-256 `1079858599c6629b828cacd96b97e4584e4faad777eeae4ba3d9d13752826dcf`).
Se activan `MBEDTLS_THREADING_C/ALT` para la API de callbacks que ya utiliza eMule.
No se deshabilitan comprobaciones criptográficas ni se sustituyen protocolos.

Compilación: las dependencias son estáticas `/MT`; Release conserva optimizaciones
y añade `/Zi`/PDB. CMake genera proyectos v141_xp; Crypto++ conserva MASM. Los generadores upstream TLS usan GEN_FILES=ON, Perl del entorno y
Jinja2/jsonschema fijados en un venv; pip freeze registra las transitivas resueltas.
Los tres
archivos TLS estáticos se agrupan con `lib.exe` para el único archive que espera
el enlace de eMule. La receta no modifica las funciones de las bibliotecas.
Los resultados de CMake se colocan en las rutas de `.lib` esperadas por la base.

`Build-Pinned.ps1` exporta el tag intacto a `evidence/baseline`, crea junctions a
las mismas dependencias y compila directamente ambos `emule.vcxproj`, evitando
las referencias a proyectos externos ausentes de la solución. No ejecuta los EXE.
Cualquier fallo se conserva con log; no se considera resuelta la compilación.
Resultados generados en CI: `evidence/build/{baseline,candidate}/{emule.exe,emule.pdb,hashes.json}`.
El paquete local conserva además fuentes completas y licencias: véase `BUILD_ARTIFACTS.md`.

## GitHub Actions

[Workflow](https://github.com/Cacheirez/eMule/blob/modernization/async-download-io/.github/workflows/windows-build.yml):
`windows-2022`, acciones oficiales fijadas por SHA, permisos de contenido de solo
lectura, máximo 45 minutos. Instala componentes, restaura fuentes y compila ambas
variantes. No ejecuta eMule, pruebas de descarga ni escenarios de disco. Guarda
logs y EXE/PDB **sin validar** durante siete días; no crea una release.
La versión de imagen/HEAD queda en `environment.json`; las imágenes alojadas
cambian, por lo que fijar fuentes no equivale a reproducibilidad binaria bit a bit.

## Evidencia local y recuperación

VS 2022 Community 17.14.37012.4, MSVC 14.44.35207 y SDK 22621/26100 presentes.
El intento inicial de solución falló con MSB3202 (sin bibliotecas). La modificación
posterior del instalador devolvió 5007; `dd_installer_20261207203334.log` especifica
que quiet/passive debe arrancar elevado. No se repitió la misma orden ni se
cambiaron protecciones.

La restauración local copió Crypto++ e id3lib y dejó TLS parcial al intentar
seguir un enlace de ejemplos (WinError 5). Se preserva todo, sin dar restauración
completa. El script ahora conserva enlaces sin dereferenciarlos. Para compilar,
preferir checkout nuevo/ruta corta o CI; no borrar automáticamente el árbol parcial.
Git para rutas largas se activa por orden, sin cambiar el registro de Windows.

Prueba nativa del registrador ya acreditada en la sesión previa:
`cmd /c tools/diagnostics/test-recorder.cmd`. No equivale al build de eMule.
