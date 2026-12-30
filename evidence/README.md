# Evidencia local reproducible

## Uso habitual sin observador — entrega completa

`ci-52863794977/`: fuente186a11a, build y suites integrales PASS. Identidades en
`artifact-verification-52863794977.json`; normal-smoke/result.json conserva cuatro
perfiles y SHA de los procesos probados. `ci-52864344305/`: actualizador3aadad6,
destino predeterminado/copia/rechazo/reversión PASS. `normal-package-semantic.json`
y sidecar `eMule-Completo-Uso-Habitual-186a11a.verification.json`: ZIP/CRC/GPL,
recursos oficiales e instalador exacto PASS. `disk-usage01` conserva suite local.
`eMule-Completo-Uso-Habitual-186a11a.zip` se entrega localmente, sin datos ni observador.
No publicar INSTALACION.txt, que solo localiza el perfil actual en el paquete local.
El volcado privado sigue en hdd-preferences-latest/. No se tocó la instalación real.
Plan y entrega pública en docs/ROADMAP.md y docs/BUILD_ARTIFACTS.md.


## Preferencias — entrega completa y pruebas finales

Cliente a4e1fae en `ci-49568250328/`; verificación EXE/PDB exacta en
`artifact-verification-49568250328.json`. Resumen sintético público saneado en
`preferences-runtime-49568250328/`. Observador404c300 local en
`build/hang-capture-preferences-404c300/` y CI en `ci-49570990675/`: once escenarios PASS.
`eMule-Prueba-HDD-Preferencias-a4e1fae.zip` y sidecar `.verification.json` conservan
paquete completo/identidades. `preferences-package-semantic.json`: PASS. Véanse
`docs/BUILD_ARTIFACTS.md` y contrato de Preferencias para límites y resultados.
Binarios/volcados privados ignorados; no publicar. Siguiente paso: prueba de Miguel
en K:, sin dar aceptación del HDD ni del escalado.


Native04 de Preferencias: PASS, incluida conservación del backup completo ante
fallo de reemplazo de un principal truncado. Cliente integral a4e1fae: CI49568250328 PASS; ver contrato de Preferencias.

## Implementación Preferencias 15-12 — historial inicial

`build/preferences-native01/` conserva el fallo inicial de compilación;
`build/preferences-native02/` conserva la primera suite PASS; native03 añade
directorio existente y conserva build /W4 /WX y suite nativa PASS con archivos
sintéticos. `build/hang-capture-preferences-2dfcb7e/`: once procesos/capturas propios conservados;
validador corregido PASS sin repetirlos. Este estado inicial queda superado por el cliente cualificado a4e1fae; ver entrega vigente.
El hito autorizado continúa en docs/ROADMAP.md; contrato en
`docs/ASYNC_PREFERENCES_CANDIDATE.md`. No se arranca eMule local ni se escribe en K:.

## Hashes real del 15-12: datos privados y análisis

`hdd-hashes-20261215/`: copia de los nueve archivos y manifest SHA-256; dos dumps
completos, historial y resultados. `module-identities.json` coteja GUID/age de ambos
con el PDB cualificado. `gui-summary.json`: cuatro episodios/76 timeouts en 5.089 sondeos.
`capture-1/2/`: comandos CDB, stacks y rings privados; resúmenes de colas y threads hash.
GUI en cierre de preferences.dat.tmp (Preferences.cpp:1450); los dos dumps pertenecen
al primer episodio. Las otras tres pausas NO tienen pila. Pico IOCP32, guarda pausada,
colas/admisiones consistentes. No publicar los originales ni logs/rings completos.
Informe público sin nombres de descargas: `docs/HDD_HASHES_PREFS_CLOSE.md`.
Cliente y paquete intactos; sin pruebas ni escrituras en K: por el agente.

## Entrega Hashes — cliente y captura cualificados

`ci-49402193027/`: artefactos completos y pruebas sintéticas; cliente `34f477c`.
`artifact-verification-49402193027.json`: SHA, GUID/age EXE/PDB y procesos probados.
`part-hash-runtime-49402193027/`: cinco reportes sintéticos seleccionados para el ZIP.
`build/hang-capture-hashes-435ebab/`: diez escenarios, identidad, resumen PASS y
volcados SOLO sintéticos privados. Helper CI 49405238994 PASS.
`build/hang-capture-hashes-6567346/`: primer ensayo local fallido de timing, conservado;
no dar PASS a esa ejecución. CI de ese mismo helper sí pasó: carrera documentada.
Los CI previos fallidos y sus diagnósticos de fixture se conservan; no entregar sus EXE.

`eMule-Prueba-HDD-Hashes-34f477c.zip`: **54429985 bytes**, SHA-256
`979b0f2c5aaef761776f0986f9fee62256aa23df04ed526c433fcfe98050c8b8`. Raíz `eMule-Prueba-Hashes`; cliente `34f477c`,
observador `435ebab`. CRC, EXE/PDB exactos y 13 fuentes GPL: PASS.

Informe público: `docs/ASYNC_PART_HASH_CANDIDATE.md`; relevo `docs/ROADMAP.md`.
No publicar ZIP, binarios, dumps ni capturas en Git. No hay prueba real del nuevo
cliente ni escrituras en K: por el agente. Siguiente paso: ensayo de Miguel.

## Captura automática real con dos dumps — 14-12-2026

`hdd-auto-capture-20261214/` conserva copia privada y SHA-256 de toda la sesión,
dos dumps de 187.708.611/209.534.403 bytes, CSV, resultados y carpetas `capture-1/2`.
GUID/age correctos. GUI 0x3a74 en NtReadFile/CreateHash/HashSinglePart/FlushBuffer;
desde temporizador y recepción. Logs CDB de pilas, scopes QPC, anillos y CSV privados.
`gui-summary.json`, `hash-timing-summary.json`, `capture-*/queues-summary.json` e
`inspect_queues.py` recuperan los resultados sin nombres de ficheros.
Listas/admisiones consistentes, pico IOCP32, guarda de payload abierta, errores cero.
El reporte público `docs/HDD_AUTO_HASH_READ.md` no incluye originales ni datos de
descargas. No publicar dumps, anillos ni logs completos. Sin cambios del cliente,
sin otro ZIP/CI; propuesta única siguiente: verificación de partes fuera de GUI.


## Ensayo real y vigilancia corregida — 14-12-2026

`hdd-capture-20261214/`: copia privada y SHA-256 de los tres archivos de sesión;
sin dumps, solo 2,658 s y fin por ventana perdida. No publicar los originales.
`build/hang-capture-main-window-v1/`: diez escenarios PASS, helper/PDB, identidad,
resumen y dumps SOLO sintéticos. `replacement-stack.log`: CDB confirma SleepEx.
Observador `02770d8`, CI 49326966116 PASS; empaquetado `b4c0a6a` sin cambio nativo.
`eMule-Actualizar-Vigilancia-02770d8.zip` y `eMule-Prueba-HDD-Vigilancia-02770d8.zip`
con `.verification.json`: CRC, fuentes/identidad y exclusión de datos en overlay PASS.
La actualización conserva las descargas de prueba; repetir real con Miguel.
No publicar binarios ni evidencia privada. Detalles en docs/CAPTURE_WINDOW_RECOVERY.md.



## Captura automática validada y paquete K: listo

`build/hang-capture-v5/` conserva helper EXE/PDB, identidad, resumen PASS de ocho
escenarios, stacks y dumps SOLO sintéticos. `launcher-check-v1/`: guardia C: PASS,
sin arrancar procesos. Ensayos previos conservados; v3 necesitó alargar el fixture
persistente y v4 localizó la carrera de ventana destruida, corregida en v5.
`eMule-Prueba-HDD-Captura-v2.zip` y `.verification.json`: CRC, EXE/PDB cliente
sin cambios y 13 fuentes GPL PASS. Helper `30b6e31`, empaquetador `8db85b9`,
CI 49173270749 PASS. No publicar los binarios ni los dumps locales.
Entrega/límites en `docs/STALL_CAPTURE.md`; prueba real K: pendiente de Miguel.


## Dump 10: candidato Tamaño, pausa todavía sin explicación completa

`hdd-extent-dump10/` conserva en privado copia/SHA-256, identidad CodeView, stacks,
PDB correcto, anillo exportado, CSV y resúmenes acotados `summary10.py`/`queues.py`.
Fuente `3024ad1`, GUI GetProp/idle MFC al capturar, sin duración demostrada.
8.192 eventos cubren solo 1,832 s; hash de parte GUI 334,519 ms y tamaño en worker
1.981,644 ms. Colas IOCP/local/entrante 0/0/0, sin tamaño/metadata pendientes en
cinco propietarios, payload 2,93 MiB y guarda abierta. No se identifica con ello
la causa de los segundos o del escalado. `!analyze -hang` no agrega temporización;
la lista kernel de `!locks` no está disponible en este dump de usuario.
Usar los resúmenes acotados, no imprimir los cientos de completions individuales.
Informe público `docs/HDD_DUMP10_SIZE_WINDOW.md`, sin datos de descargas, dumps ni
capturas. Sin cambios del cliente, escrituras de prueba K: ni CI repetida.

## Candidato de tamaño: evidencia preservada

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

Paquete `evidence/eMule-Prueba-HDD-Tamano-3024ad1.zip`, 51448342 bytes; SHA-256
`56a64dd2bd7186d0b82f660d4e4cb940cfebc60b549fc2915cf6d14d36f7b573`. CRC, binarios, configuración y 12 archivos de fuentes GPL PASS.
Raíz `eMule-Prueba-Tamano`, recursos oficiales, cuatro idiomas, EXE/PDB emparejados,
configuración independiente y evidencia técnica sintética. Anteriores conservados.

EXE 9469952 bytes; SHA-256 `3f14c7333c559d24ccbc3aa196f7c8c2c7235adfa26b97b49843ba0d3b7e3dbf`.
PDB 56709120 bytes; SHA-256 `8d6c972294c6f0a9bfa13c1ff9b01601813cfaeb283c2b2020124181c7cb2c3a`.
GUID `b471d5fd-34b6-4f93-8fd9-80c991b35fc6`, age 1, coincidente entre CodeView y PDB.
Artefactos en `evidence/ci-48986401284` y verificación
`evidence/artifact-verification-48986401284.json`; verificación ZIP adyacente al paquete.
El relevo posterior es documental: cliente y fuentes empaquetadas son `3024ad1`.

## Dump 9: candidato Metadatos, mejora parcial

`hdd-metadata-dump9/` conserva en privado copia del dump y SHA-256, identidad
CodeView, stacks con PDB emparejado, anillo exportado, CSV y resúmenes reproducibles
`summarize.py`/`queues.py`. Fuente `cb36760`; GUI idle al capturar, dos scopes
FileLength GUI de 3,258/4,148 s; metadata inactiva, 32 IO pendientes STATUS_PENDING,
sin errores de aplicación pendientes en diez propietarios. Dos completions a
99,87 s desde encolado, no una medición exclusiva de latencia física.
Evento disk 153 posterior y correlación K: → disco USB 9 preservados en local;
la primera consulta restringida denegada no se cuenta como cero eventos.
Informe público `docs/HDD_DUMP9_METADATA_LENGTH.md`, sin dump, capturas ni nombres
de descargas. Sin escrituras en K:, cambios del cliente ni repetición de CI.

## Candidato metadata: evidencia preservada

[CI 48822352710](https://github.com/Cacheirez/eMule/actions/runs/48822352710): **PASS**, fuente `cb36760675a3d9549788fffdfe09a1db2211e9b1`.
Cuatro suites nativas v141 (sync/payload, crecimiento, IOCP32 y metadata),
compilación referencia/candidato x64 Release y 33 comprobaciones TLS PASS.
Tres modos de arranque/cierre y 36 respuestas WM_NULL sin timeout en reposo;
el candidato crea una descarga sintética, guarda principal/backup idénticos,
cierra, vuelve a arrancar sin URI y el loader real restaura una descarga.
Segundo cierre correcto; .part de 0 bytes y formato 0xe0/hash esperados.
Perfil conflictivo, registro, asociaciones y autostart simulados preservados.
Firewall bloquea red; no hay transferencias ni prueba del HDD K:.

Paquete `evidence/eMule-Prueba-HDD-Metadatos-cb36760.zip`, 51424048 bytes; SHA-256
`36a68b5abce0d8eb9d5f5c9b6e76b69f07068c2a2b5eb59a9f0795bae1c63a43`. CRC, binarios, configuración y 12 archivos de fuentes GPL PASS.
Raíz `eMule-Prueba-Metadatos`, recursos oficiales, cuatro idiomas, EXE/PDB,
configuración independiente y evidencia técnica sintética. Anteriores conservados.

EXE 9464832 bytes; SHA-256 `6412e27620ab8a8323acf2c17872aeca821f2bd751127dac1032a308798d5e32`.
PDB 56692736 bytes; SHA-256 `4893db3cb48b7c72a0d093c4fe9cbef685dc1fecc41a9b0b1da0540ed2001ea7`.
GUID `00b32a55-58d4-4729-b689-5a565b46f45d`, age 1, coincidente entre CodeView y PDB.
Artefactos en `evidence/ci-48822352710` y verificación
`evidence/artifact-verification-48822352710.json`; verificación ZIP adyacente al paquete.
El relevo posterior es documental: el cliente y las fuentes empaquetadas son `cb36760`.

- `baseline-build.log`: único intento `MSBuild srchybrid/emule.sln /m /t:Build
  /p:Configuration=Release /p:Platform=x64 /nologo /v:minimal`; exit 1/MSB3202.
- `tools/Build-Release.ps1 -VerifyOnly`: exit 2, detecta seis proyectos externos,
  MFC y v141_xp ausentes. SDK 26100 presente.
- `cmd /c tools/diagnostics/test-recorder.cmd`: PASS disabled y enabled; x64 MSVC
  14.44.35207, 4 productores, 80000 muestras, wrap y colisión forzada. Anillo 720896 B.
- `python tools/diagnostics/decode.py evidence/recorder-test.bin --frequency 10000000
  --csv evidence/recorder-test.csv`: 8192 muestras válidas, sin fallo.
- Decodificador: prueba sintética de ordenación, exclusión de ranura ocupada y
  rechazo de longitud/tipo inválidos superada.
- Generador: dos archivos de 1 MiB con SHA-256 verificado aparte y rechazo de
  directorio existente. Sonda GUI/build: sintaxis PowerShell válida; props XML válido.

Logs, EXE, PDB, dump, binario del anillo y CSV son locales, ignorados por Git.
Hay muestras de ventanas de eMule en CI aislada; no hay capturas de descargas/HDD.
Consultar `docs/TEST_RESULTS.md`.

## Compilación completa comprobada

- Run `47963037917`, fuentes `ac1a688`: PASS de ambas variantes x64 Release/PDB.
- `artifact-verification-47963037917.json`: SHA-256, tamaños y GUID/age EXE/PDB.
- `ci-47963037917-binaries` y `ci-47963037917-logs`: artefactos descargados sin ejecutar.
- `emule-diagnostico-x64-ac1a688.zip`: paquete de diagnóstico con fuentes/licencias;
  CRC, cuatro hashes de binarios y once hashes de fuentes PASS.
- `reference-official/eMule0.72a_x64.zip`: referencia oficial independiente verificada.
- Ese paquete original solo acreditaba compilación; el smoke posterior usa
  exactamente sus mismos EXE/PDB. Relevo y hashes: `docs/BUILD_ARTIFACTS.md`.

## Smoke aislado y entrega para HDD

- `ci-47974082220-runtime`: PASS completo, tests `473542d`, aplicaciones `ac1a688`.
  TLS 33/33; tres arranques/cierres con código 0, 36 WM_NULL sin timeout en reposo;
  rutas config/Temp/Incoming propias, firewall activo y sin descargas.
- `ci-*-failure.log` y resultados de intentos anteriores conservan los errores del
  test y fixture, sin convertirlos en fallos del juego ni borrar evidencias.
- `emule-diagnostico-x64-hdd.zip`: 70567122 bytes, SHA-256
  `ebb2ce48b9424ab71617fad15a5258249f5979f797ba1d38882bd965b6fd2e96`.
  `delivery-hdd-verification.json`: CRC, cuatro binarios y 12 fuentes PASS.
- Siguiente tarea única: primera reproducción con el HDD de Miguel; procedimiento
  `docs/HDD_REPRO.md`. Ninguna prueba ha usado su perfil o sus descargas habituales.

## Cliente completo HDD vigente

[CI 48034932883](https://github.com/Cacheirez/eMule/actions/runs/48034932883): **PASS** sobre `1fc625798dd90a47077cbc478108301e9835f805`.
Compilación integral referencia/candidato x64 Release, test nativo v141 y TLS
33 comprobaciones, cero fallos. Tres arranques/cierres con código 0 y 36 respuestas
WM_NULL sin timeout en reposo. Candidato off/on conserva el perfil conflictivo,
modo HKCU, inicio automático y asociación simulados; rutas propias comprobadas.
Esto no mide rendimiento con descargas ni prueba el HDD real.
- `ci-48034932883`: evidencia y EXE/PDB originales preservados.
- `artifact-verification-48034932883.json`: PE/PDB emparejados y hashes PASS.
- `eMule-Prueba-HDD-1fc6257.zip`: 51310981 bytes,
  SHA-256 `28957bc1fe511084b37bbb4ae2a1c36c724634d863aaed4a39d083f575b98bb2`; CRC, configuración y 12 fuentes PASS.
- `async-sync-test-run09.log` y `recorder-budget-validation.log`: PASS local.
- Siguiente paso único: ensayo del WD por Miguel. No se ha usado K:.

## Dump real HDD 11-12-2026

- hdd-dump-20261211: copia privada de dump, stacks, anillo y resumen de colas.
- PDB coincide con candidato 1fc6257; anillo activo, 8.192 eventos / 0,682 s.
- Dump SHA-256 `aa3a57e80a64407fd7ebcce70b8146cd02c7152452745af66165d0b844de0b18`.
- Candidato no aceptado; informe público sin nombres de descargas en
  docs/HDD_DUMP_20261211.md. Miguel precisa paradas breves y aporta segundo dump.

## Segundo dump HDD 11-12-2026

- `hdd-dump2-20261211`: volcado privado, stacks, anillo y colas.
- SHA-256 `28d75d083b1ebd4cbe34171d2f4194f04d31811e07089413b7ab034980402f2c`.
- GUI en SetEndOfFile dentro de recepción; ampliación de 184.320 bytes.
- Comparación y límites en `docs/HDD_DUMP2_20261211.md`. No publicar dumps/logs.

## Segundo cliente completo HDD: ampliación normal

Resultado real posterior: dumps 3–6 analizados en `hdd-residual-20261211`.
GUID/age comprobados por dump, hashes y contadores en `summary.json`; pilas y
anillos privados. GUI en backup INI, hasta 9.391 peticiones kernel pendientes.
No hay nueva corrección ni aceptación final; informe `docs/HDD_RESIDUAL_20261211.md`.

[CI 48680454122](https://github.com/Cacheirez/eMule/actions/runs/48680454122): **PASS**, fuentes `6b9f4df52164fcac57221d137ee759260a13ee6c`. Compilación x64 Release referencia/candidato,
ambas suites nativas v141 (sync/payload y crecimiento), TLS 33 comprobaciones,
tres arranques/cierres con código 0 y 36 respuestas WM_NULL en reposo sin timeout.
Perfil conflictivo, registro, asociaciones y autostart simulados preservados.
No acredita comportamiento real con descargas en K:.

- `ci-48680454122`: build y evidencia originales, sin datos privados del HDD.
- `artifact-verification-48680454122.json`: GUID/age y hashes PASS.
- `eMule-Prueba-HDD-Resize-6b9f4df.zip`: 51351774 bytes; SHA-256 `1f19e45f66417096dd8bc32acd98e9145d377524829f83eef76749aca5b95438`.
- `build/async-growth02`: pruebas locales focalizadas PASS.
- Siguiente paso: prueba real de Miguel. No se ha tocado K: automáticamente.

## Cliente completo IO32

Dump 8 en `hdd-io32-dump8`: sí corresponde a IO32, máximo 32. GUI en backup
`.part.met`, espera mínima 11 s y reintentos System de K: posteriores a la captura.
Identidad/hash, logs, anillo y eventos conservados privados. Informe técnico
`docs/HDD_DUMP8_IO32_METADATA.md`. Ensayo reproducido, aceptación no conseguida.

Dump 7 analizado después, en `hdd-io32-dump7`: el módulo real es `1fc6257`, no
IO32. Copia privada, SHA/GUID en identity.json y logs con sus símbolos correctos.
Comprobados los tres EXE instalados por SHA; no se modificaron ni ejecutaron.
Informe técnico `docs/HDD_DUMP7_IDENTITY.md`; ensayo de IO32 identificado pendiente.

[CI 48769857626](https://github.com/Cacheirez/eMule/actions/runs/48769857626): **PASS**, fuente `6990c8459f403e6ba2ef72ef8c600234d8bce99d`.
Tres suites nativas v141 (sync/payload, crecimiento y pump IOCP), compilación
referencia/candidato x64 Release, TLS 33 comprobaciones; tres arranques/cierres
con código 0 y 36 respuestas WM_NULL en reposo sin timeout. Perfil conflictivo,
registro, asociaciones y autostart simulados preservados. Sin descargas/HDD real.

- `ci-48769857626`: build y evidencia originales, sin datos privados del HDD.
- `artifact-verification-48769857626.json`: PE/PDB emparejados y hashes PASS.
- `eMule-Prueba-HDD-IO32-6990c84.zip`: 51375256 bytes; SHA-256 `5e04a404da6eabdf03d14eb3cb5eff36ad9c837a861208124b019ac194860f71`.
- `build/bounded-io01`: pruebas locales focalizadas PASS.
- Informe técnico publicado con autorización; dumps/capturas privados en sus
  directorios anteriores. Ninguna prueba automática sobre K:. HDD PENDIENTE.
