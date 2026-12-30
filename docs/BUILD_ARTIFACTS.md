# Artefactos y relevo — 14 de diciembre de 2026

## Entrega vigente — uso habitual sin observador

Fuente `186a11a`, [CI52863794977](https://github.com/Cacheirez/eMule/actions/runs/52863794977) PASS. Compilación normal sin hooks de pruebas,
cuatro perfiles (incluido local marcado), identidad/configuración conservadas,
recarga de descarga y 48 respuestas GUI PASS. Ocho suites nativas, TLS33 y ensayo
integral de metadata/MD4/AICH/ICH/Preferencias/cierre PASS. Actualizador `3aadad6`,
[CI52864344305](https://github.com/Cacheirez/eMule/actions/runs/52864344305) PASS: destino predeterminado, backup, rechazo de hash,
recuperación y conservación de config/créditos/parciales/completos/recursos propios.

Paquete local `evidence/eMule-Completo-Uso-Habitual-186a11a.zip`: **51573547 bytes**,
SHA-256 `78455e5e686c4f8a6ce9e77b256e1521414892eca125074fcad62c5208edb987`. Raíz `eMule-Uso-Habitual`.
CRC, EXE/PDB coincidentes, 218 recursos oficiales idénticos y doce archivos de
fuentes GPL PASS. Sin perfil, descargas, volcados ni observador en el ZIP.
El destino privado figura solo en INSTALACION.txt del paquete local; nunca en Git.

EXE: 9523712 bytes, SHA-256 `a35a449d7e9fad04fe55471e3210821fdca6487cdf05044ef6d5ea7317345d4d`.
PDB: 57094144 bytes, SHA-256 `7ca177603d8d0d36aab5cf2e31091d9d0654c1654528e0ea32240030dee20311`.
GUID `d4a829c2-6023-45a2-8cb8-5c478c67fd8b`, age1. El actualizador incluido coincide exactamente
con el generador que pasó CI. Preserva el perfil local actual mediante marcador
emule.portable sin modificar HKCU. Retira herramientas y lanzadores de observación
al respaldo; no borra capturas. No se ha actualizado ni arrancado la instalación
real desde Codex. Aplicación y uso HDD: PENDIENTES de Miguel.
[Contrato y límites](ASYNC_DISK_USAGE.md).

## Entrega anterior — Preferencias, 15-12-2026

Hito F2-PREFS-SNAPSHOT completado técnicamente; **HDD/escalado PENDIENTES**.
Cliente `a4e1fae`, [CI49568250328](https://github.com/Cacheirez/eMule/actions/runs/49568250328) PASS.
Observador `404c300`, once escenarios locales y
[CI49570990675](https://github.com/Cacheirez/eMule/actions/runs/49570990675) PASS.
Snapshots de Preferencias, backups/reemplazo fuera de GUI y barreras de cierre;
segunda captura reservada para otra pausa tras tres respuestas correctas.

Paquete completo local `evidence/eMule-Prueba-HDD-Preferencias-a4e1fae.zip`,
raíz `eMule-Prueba-Preferencias`, **54525013 bytes**.
SHA-256 `95c7fb58b14783ff10f6c60c4e6b3dc16874e61316cd228402941e8ca67d6ecf`.
CRC, EXE/PDB exactos, trece archivos de fuentes GPL, lanzador idéntico al cualificado,
seis recursos oficiales de config intactos y configuración numérica aislada: PASS.
Sin volcados, capturas ni descargas; ZIP y símbolos fuera de Git.
No se ha arrancado eMule localmente ni escrito en K:.
[Contrato y pruebas](ASYNC_PREFERENCES_CANDIDATE.md).


## Resultado real del 15-12: Hashes sigue con pausas

La versión `34f477c` ha sido probada: identidad PASS, cuatro episodios sin respuesta.
Las dos capturas son de la misma pausa al guardar preferencias; no hay dumps de
las otras tres. El cambio de hash se observa funcionando fuera de GUI, pero la
congelación global sigue sin aceptación. [Análisis](HDD_HASHES_PREFS_CLOSE.md).
No se ha recompilado ni generado otro ZIP por este análisis. Las entregas siguientes
quedan como evidencia y recuperación, no como prueba de resolución del HDD.

## Entrega anterior: Hashes y captura en NVMe

`evidence/eMule-Prueba-HDD-Hashes-34f477c.zip`: **54429985 bytes**, SHA-256
`979b0f2c5aaef761776f0986f9fee62256aa23df04ed526c433fcfe98050c8b8`. Raíz `eMule-Prueba-Hashes`; cliente `34f477c`,
observador `435ebab`. CRC, EXE/PDB exactos y 13 fuentes GPL: PASS.

EXE cliente: 9496576 bytes, SHA-256 `04f70b3999c245d5bb6c660800e1644b5c3a069b6e2409ea8756cdf7160ff4e4`.
PDB: 56872960 bytes, SHA-256 `8a6580269e436afa9945456e2219650b2b1ceef20fed47fd52f4d5381a9ae570`.
GUID `44b3a83c-5130-4177-8b19-fd0cb3f13cb7`, age 1.
Helper EXE `ee179cf640b9cc5438b772b92d9eb64fc89088d074789fd944ca0ff7a6998558`;
PDB `b9403b4e45e96c2a6e13366ab0fc830f85de2ce206fcccefed851fff53d3c85c`.

Cliente CI 49402193027 y helper CI 49405238994/local: PASS. Identidad de fuentes,
EXE/PDB y procesos probados coincidente. Lanzador idéntico al ya cualificado con
guardia K:, INI portable limpio y seis recursos de configuración oficiales intactos.
No hay dumps/descargas privadas; ZIP solo local, no publicado en Git.
[Pruebas](TEST_RESULTS.md), [pasos de ensayo](HDD_REPRO.md).
**Reproducción HDD/escalado PENDIENTE de Miguel.** No se ha tocado K:.

## Histórico de entregas y ensayos anteriores

## Estado del último ensayo: captura válida, cliente aún bloqueado

Miguel ha probado el observador corregido: dos dumps completos y 16 min de historial,
con cierre normal. El análisis localiza en ambas muestras ReadFile para verificar
partes en la GUI, desde temporizador y recepción. El cliente `3024ad1` **NO queda
aceptado**. [Informe](HDD_AUTO_HASH_READ.md). El siguiente cambio recomendado es
verificación asíncrona de partes con integridad/errores/cierre conservados.
No se ha generado otro cliente/ZIP ni se repite CI por este análisis; las entregas
siguientes siguen conservadas y verificadas. No se necesita otra captura manual.


## Entrega anterior: actualización de vigilancia sin perder la prueba

Observador nativo `02770d8`, [CI 49326966116](https://github.com/Cacheirez/eMule/actions/runs/49326966116) PASS; entrega `b4c0a6a`.
Cliente exacto `3024ad1`, sin recompilar. Diez casos locales y CDB PASS.

- Actualización: `evidence/eMule-Actualizar-Vigilancia-02770d8.zip`, **2.875.644 bytes**.
  SHA-256 `21838205d0a8c4a032362f2109d4ea80e5d3bc89f8d6a3c3e68b2901fa2c303c`.
  Incluye helper, lanzadores, contrato y fuente GPL propia. No incluye `emule.exe`,
  configuración, Temp ni Incoming: puede aplicarse sobre la carpeta de prueba actual.
- Completo: `evidence/eMule-Prueba-HDD-Vigilancia-02770d8.zip`, **54.311.102 bytes**.
  SHA-256 `e5b75daa56726d5fc84e1c007d2665f55c551aab4f2cd877aff029c2ee669ee6`.
  Raíz `eMule-Prueba-Captura`, EXE/PDB del cliente intactos y 13 fuentes GPL.
- Helper EXE `fa351b619e3668d04ccef40b2a7ca0364f394d1f7e8b3ad95c02d1338ddfa87a`;
  PDB `d1acc715ae10e824f11692dc1363949d9884a3b5f6fbad365658a12909ac65fd`.

CRC, identidad de helper/fuentes y exclusiones de la actualización: **PASS**.
No se han modificado K: ni las descargas de Miguel. Ensayo real pendiente.
[Motivo y límites](CAPTURE_WINDOW_RECOVERY.md), [pasos K:](HDD_REPRO.md).

## Entrega anterior preservada (v2, observador sustituido)



## Entrega v2 histórica: observador externo y cliente completo

`evidence/eMule-Prueba-HDD-Captura-v2.zip`, raíz `eMule-Prueba-Captura`,
54.318.807 bytes; SHA-256
`93e5111c414475e69996fa70cbd6f77e1bcd05b0bf6d0be2ee151bdabc97d49c`.
CRC, 13 fuentes GPL e identidad de binarios: PASS. Cliente `3024ad1` intacto;
observador `30b6e31`, fuente de entrega `0565536`, CI 49173270749 PASS.
El empaquetador conserva assets oficiales y excluye del contrato el hash circular.
Helper EXE SHA-256 `c9d703889d9fc19cbf7d577addacbf97de3a7ab3c3503607a70270ae7485739d`;
PDB `11204961769690d7beca922e60aa341b1243363895ea139fc40a2866cb4e519e`.
Lanzador `INICIAR_CAPTURA.cmd`, historial/dumps en C:; no otro cliente recompilado.
Ver [contrato/pruebas](STALL_CAPTURE.md) y [pasos K:](HDD_REPRO.md).
La reproducción y aceptación del HDD/escalado siguen pendientes.

## Entrega anterior preservada


Ensayo de Miguel del candidato Tamaño: **pausa reproducida, no aceptado**. Dump 10
identificado; registro de solo 1,832 s e insuficiente para explicar la pausa completa.
Informe [HDD_DUMP10_SIZE_WINDOW.md](HDD_DUMP10_SIZE_WINDOW.md). No se ha generado
otro cliente en este bloque; fuente, EXE/PDB y hashes de la entrega siguen vigentes.

## Cliente reutilizado: consultas y validación del tamaño en worker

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

Ensayo de Miguel del candidato Metadatos: **mejora parcial, no aceptado**. Dump 9
identificado; pausas residuales GetLength en GUI. Informe
[HDD_DUMP9_METADATA_LENGTH.md](HDD_DUMP9_METADATA_LENGTH.md). Aquel bloque de
análisis no generó otro cliente; la identidad y hashes de la entrega anterior
se conservan a continuación como historial.

## Entrega anterior: metadata en segundo plano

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

## Entrega anterior: IOCP con cota 32

[CI 48769857626](https://github.com/Cacheirez/eMule/actions/runs/48769857626): **PASS**, fuente `6990c8459f403e6ba2ef72ef8c600234d8bce99d`.
Tres suites nativas v141 (sync/payload, crecimiento y pump IOCP), compilación
referencia/candidato x64 Release, TLS 33 comprobaciones; tres arranques/cierres
con código 0 y 36 respuestas WM_NULL en reposo sin timeout. Perfil conflictivo,
registro, asociaciones y autostart simulados preservados. Sin descargas/HDD real.

Paquete local `evidence/eMule-Prueba-HDD-IO32-6990c84.zip`, 51375256 bytes.
SHA-256 `5e04a404da6eabdf03d14eb3cb5eff36ad9c837a861208124b019ac194860f71`. CRC y 12 archivos de fuentes GPL PASS.
Raíz `eMule-Prueba-IO32`, recursos/idiomas oficiales, EXE/PDB, configuración nueva,
fuentes exactas compiladas y evidencia técnica. Los paquetes anteriores se conservan.

EXE 9453568 bytes; SHA-256 `5cec419311fc651f40f717ab723e717934106ab60afe43968e7effded2ffdee5`.
PDB 56659968 bytes; SHA-256 `19bcaa4a94593b8d30e50fe2adb8581402ef8b35da959831f2a937aad6c010fd`.
GUID `8dd46406-ec0a-4e6d-9878-00b8db1e60ea`, age 1, coincidente con CodeView.
Artefactos originales preservados en `evidence/ci-48769857626` e informe
`evidence/artifact-verification-48769857626.json`; verificación ZIP adyacente al paquete.
Relevo posterior solo documental; aplicación y fuentes del ZIP corresponden a `6990c84`.
HDD probado en dump 8: cota 32 verificada, bloqueo GUI en `.part.met.bak`
persistente; sin aceptación final. [Análisis](HDD_DUMP8_IO32_METADATA.md).

## Entrega anterior: ampliación, mejora parcial sin aceptación final

### Candidato 6b9f4df

[CI 48680454122](https://github.com/Cacheirez/eMule/actions/runs/48680454122): **PASS**, fuentes `6b9f4df52164fcac57221d137ee759260a13ee6c`. Compilación x64 Release referencia/candidato,
ambas suites nativas v141 (sync/payload y crecimiento), TLS 33 comprobaciones,
tres arranques/cierres con código 0 y 36 respuestas WM_NULL en reposo sin timeout.
Perfil conflictivo, registro, asociaciones y autostart simulados preservados.
No acredita comportamiento real con descargas en K:.

Paquete local `evidence/eMule-Prueba-HDD-Resize-6b9f4df.zip`, 51351774 bytes.
SHA-256 `1f19e45f66417096dd8bc32acd98e9145d377524829f83eef76749aca5b95438`. CRC y 12 archivos de fuentes GPL PASS.
Carpeta raíz `eMule-Prueba-Resize`, con recursos/idiomas oficiales, EXE/PDB,
configuración nueva y evidencia. Original y candidatos anteriores preservados.

EXE: 9450496 bytes; SHA-256 `bee0413b71d82bad11b14a61bf92ac59594352cd06d807ed9ae846c2beb46497`.
PDB: 56635392 bytes; SHA-256 `3637895e9bdc11a1d5b66e81d7423f41528ecb5125e3e661b8e717e3cef7c855`.
GUID `94041a7e-33ba-45e8-b9b3-778ac1ae8388`, age 1, coincidente con CodeView.
Descarga original CI preservada en `evidence/ci-48680454122`; informe
`evidence/artifact-verification-48680454122.json` y verificación ZIP adyacente.
Fuentes exactas compiladas incluidas. El relevo posterior solo modifica documentos.
Ver [HDD_REPRO.md](HDD_REPRO.md). Prueba real de este candidato PENDIENTE.

## Entrega anterior: sincronización periódica (no aceptada en HDD)

### Candidato 1fc6257

[CI 48034932883](https://github.com/Cacheirez/eMule/actions/runs/48034932883): **PASS** sobre `1fc625798dd90a47077cbc478108301e9835f805`.
Compilación integral referencia/candidato x64 Release, test nativo v141 y TLS
33 comprobaciones, cero fallos. Tres arranques/cierres con código 0 y 36 respuestas
WM_NULL sin timeout en reposo. Candidato off/on conserva el perfil conflictivo,
modo HKCU, inicio automático y asociación simulados; rutas propias comprobadas.
Esto no mide rendimiento con descargas ni prueba el HDD real.

Paquete local: `evidence/eMule-Prueba-HDD-1fc6257.zip`, 51310981 bytes.
SHA-256 `28957bc1fe511084b37bbb4ae2a1c36c724634d863aaed4a39d083f575b98bb2`. CRC y 12 archivos de fuentes GPL PASS.
Incluye recursos y lenguajes oficiales, configuración nueva, CMD de arranque,
EXE/PDB emparejados y evidencia técnica. Nunca se ha ejecutado sobre K:.

EXE: 9448448 bytes; SHA-256 `45027c3b601111f6ab6610bdffb38d25100d225f94bf0482b6f9b45fed0abf55`.
PDB: 56610816 bytes; SHA-256 `1c8a343a885987152a8f38686028fd484b52286fd577c7f0069ffe7e53a688cd`.
GUID `e6a031bf-9fdb-4e92-9d93-8891d7f1f5c2`, age 1, coincidente con CodeView del EXE.

Recuperación: artefactos `untested-windows-x64-baseline-candidate` y
`windows-build-evidence` del run anterior, preservados en `evidence/ci-48034932883`.
El nombre histórico del artefacto binario no describe el smoke posterior del mismo run.
Empaquetador reproducible: `tools/Package-Portable.py`; informe local
`evidence/eMule-Prueba-HDD-1fc6257.verification.json`. Fuentes exactas compiladas
incluidas en el ZIP; el commit de relevo posterior solo modifica documentación.
Instrucciones sencillas: [HDD_REPRO.md](HDD_REPRO.md). HDD real PENDIENTE.

## Evidencia histórica: paquetes anteriores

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
