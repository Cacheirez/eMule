# Pruebas y estado — 14 de diciembre de 2026

## Espacio ocupado y versión habitual — PASS técnico

Cliente186a11a: [CI52863794977](https://github.com/Cacheirez/eMule/actions/runs/52863794977) PASS. Ocho suites nativas (/W4 /WX), TLS33,
modos baseline/candidate-off/on y metadata/MD4/AICH/ICH/Preferencias/cierre PASS.
Normal sin hooks: perfiles usuario/público/local y local marcado con HKCU0 en
conflicto; identidad61, claves desconocidas, límites y rutas conservados, una
parcial reanudada, ocho aperturas/cierres y 48 respuestas GUI PASS.
Consulta: API sintética bloqueada con 10.000 lecturas del propietario sin espera,
renombrado/cancelación, error/reintento acotado, cola32, Stop seguro, ocupación
física sparse y presupuesto de espacio independiente de caché: PASS local y v141.

Actualizador3aadad6, [CI52864344305](https://github.com/Cacheirez/eMule/actions/runs/52864344305) PASS: destino por archivo predeterminado,
backup verificado, sustitución y retirada de observador/launchers, rechazo de hash
incorrecto y recuperación tras escritura fallida. Configuración, identidad,
créditos, parciales, completos y web personalizado preservados en fixtures.
ZIP/EXE/PDB/218 recursos originales/12 fuentes GPL/CRC: PASS.
No se ejecutó el cliente local ni se aplicó el actualizador a datos reales.
Uso HDD/escalado de esta versión: PENDIENTE. Los resultados siguientes son históricos.

Primera CI264cc0b cancelada para incorporar selección explícita del perfil actual;
no se acredita como PASS. Actualizador1890322 falló por certutil y marcador vacío;
se reprodujo el error y se dio contenido al marcador, manteniendo hashes/aserciones.


## Nuevo volcado de Preferencias — bloqueo localizado; HDD no aceptado

Identidad a4e1fae/GUID f99f69e5-a4df-41b3-899d-08f7e9ffc08b age1: PASS.
424.484.092 bytes, 17 hilos; símbolos coincidentes. GUI en NtClose dentro de
GetCompressedFileSizeW, desde GetInfoSummary/OnLvnGetInfoTip. Preferencias y
metadata inactivos; validación de extensión en trabajador. Diagnóstico de memoria
desactivado: duración y otras pausas PENDIENTES. Payload retenido 94,872 MiB y
admisión pausada en la muestra; no es una medida de velocidad ni causa demostrada.
Esto no invalida los PASS sintéticos previos, pero sí impide aceptar ausencia de
bloqueos. Sin nuevo build ni tests repetidos por este análisis; original conservado
localmente y sin publicar. Corrección y versión habitual: PENDIENTES.


## Preferencias — validación final PASS, HDD pendiente

Cliente a4e1fae, CI49568250328: siete suites nativas, TLS33, tres modos de
arranque/cierre (36 sondeos GUI), metadata y MD4/AICH/ICH/finalización de 64 KiB
(8 sondeos) PASS. Guardado real: 100 snapshots/coalescing, Close bloqueado mientras
GUI responde, revisiones y escritor concurrente, errores/reintento, claves UTF-8
(225/937), identidad y reset/restauración de estadísticas PASS. Reinicio con binario
truncado e INIs ausentes: backups, identidad, seis respuestas GUI y cierre PASS.
Native04 cubre conservar el backup completo al fallar el reemplazo de un principal
truncado. No se convierte la codificación histórica de los archivos.

Observador404c300: once escenarios propios local y CI49570990675 PASS, incluida
una captura en pausa persistente y dos en episodios separados. ZIP completo,
CRC, símbolos/EXE, fuentes GPL y lanzador cualificado: PASS. Sin prueba local del
cliente ni escrituras en K:. Reproducción HDD/escalado: PENDIENTE de Miguel.
[Identidades y entrega](BUILD_ARTIFACTS.md). Los estados iniciales siguientes son históricos.


Native04 de Preferencias: PASS, incluida conservación del backup completo ante
fallo de reemplazo de un principal truncado. Cliente integral a4e1fae: CI49568250328 PASS; ver contrato de Preferencias.

## Preferencias asíncronas — historial inicial de validación

`preferences-native03`: MSVC local x64 /W4 /WX PASS, incluido directorio existente. Fallos por etapa preservan el
principal, backups/orden, escritura corta/cero, identidad, admisión acotada, bombeo
GUI durante Close bloqueado y Stop drenando trabajo activo. Primera compilación
native01 falló por const de lectura atómica y comparación signed/unsigned en el
test; corregidos sin quitar /WX. Once escenarios locales del observador PASS con validador corregido; build
completo/ensayos MFC entonces PENDIENTES, superados en CI49568250328. [Contrato](ASYNC_PREFERENCES_CANDIDATE.md).

## Ensayo real Hashes 15-12 — análisis PASS; bloqueo HDD reproducido

43 min 28 s, 5.089 sondeos/76 sin respuesta y cuatro episodios. Dos dumps válidos
con símbolos exactos: misma primera pausa, GUI en NtClose/fclose de preferences.dat.tmp
(Preferences.cpp:1450) desde Save/OnDestroy. Sin pilas de las otras tres pausas.
HashRead de 6,544 s en trabajador, ninguno GUI en el anillo conservado. IOCP pico32,
80,5 MiB pendientes/guarda pausada y contadores de error inspeccionados a cero.
DPI válido96/awareness0; no se demuestra un cambio DPI durante la pausa.
**HDD/escalado NO ACEPTADOS**. Cliente/CI/ZIP anteriores intactos; no repetir tests
por un informe. [Evidencia, intervalos y siguiente corrección](HDD_HASHES_PREFS_CLOSE.md).

## Partes fuera de GUI — PASS técnico; HDD pendiente

Cliente `34f477c`: [CI 49402193027](https://github.com/Cacheirez/eMule/actions/runs/49402193027) **PASS**.
Seis suites nativas v141, TLS (33 casos), arranque/cierre en tres modos con 36
sondeos WM_NULL sin timeout, metadata primaria/backup/cierre/recarga: PASS.
Fichero sintético de 64 KiB: verificación de parte diferida, hash final,
validación de tamaño, traslado íntegro a Incoming, Temp vacío y cierre: PASS
(9 respuestas GUI muestreadas; no equivale a toda interacción ni a carga real).
Worker de producción: MD4/SHA1 conocidos, árbol AICH de dos bloques y parte derecha
completa, discrepancias MD4/AICH, generación obsoleta, hashset ausente, ICH,
AICH parcial, disponibilidad tras hash negativo y revocación de completar: PASS.

Observador `435ebab`: diez escenarios locales MSVC x64 `/W4 /WX` y
[CI 49405238994](https://github.com/Cacheirez/eMule/actions/runs/49405238994) PASS.
Cuota/rotación, identidad, historial separado, fallback, cierre y recuperación
de ventana: PASS. Los fallos previos del fixture ICH y de timing local del helper
se conservan, sin omitir aserciones; el deadline real sigue en 20 s.
[Contrato y limitaciones](ASYNC_PART_HASH_CANDIDATE.md).

`evidence/eMule-Prueba-HDD-Hashes-34f477c.zip`: **54429985 bytes**, SHA-256
`979b0f2c5aaef761776f0986f9fee62256aa23df04ed526c433fcfe98050c8b8`. Raíz `eMule-Prueba-Hashes`; cliente `34f477c`,
observador `435ebab`. CRC, EXE/PDB exactos y 13 fuentes GPL: PASS.

La prueba real del nuevo cliente en K: sigue PENDIENTE.

## Dos capturas reales: lectura de hash de parte en GUI — diagnóstico localizado

Prueba del 14-12-2026, 17:11–17:27 Madrid: observador actualizado válido,
1.810 sondeos/115 fallidos, dos snapshots completos y cierre solicitado normal.
Símbolos cliente `3024ad1`, GUID/age y scopes QPC correctos: PASS del análisis.
En ambas pilas la GUI está en NtReadFile/CreateHash/HashSinglePart/FlushBuffer:
primera desde temporizador, segunda desde recepción de paquetes. Scopes activos
al menos 1,281 y 2,901 s, sin dar esa cota como duración total de cada hash.
Listas/admisiones consistentes: pendientes IOCP 28/20, pico 32 y payload
18,34/30,36 MiB con guarda abierta. Sin error del puerto ni escritura/tamaño/
metadata fallidos o pendientes en esas muestras. Historial hasta 15,708 s entre
primer timeout y respuesta, también mucho después de acabar de escribir dumps.
No permite atribuir todas las pausas, escalado o fallo físico/red.
**HDD NO ACEPTADO.** Siguiente recomendación: verificación de partes fuera de GUI,
sin quitar MD4/AICH/ICH y con aplicación de resultados/cierre seguros.
[Informe y contrato propuesto](HDD_AUTO_HASH_READ.md). Sin cambios del cliente ni
nuevo ejecutable/CI por un análisis documental.


## Selección y recuperación de ventana — PASS técnico, repetición real pendiente

Sesión real de 14-12-2026: 2,658 s, error 1400/fin `target_window_closed`, cero
timeouts, intentos y dumps. Miguel comunica dos pausas con recuperación y velocidad
0 global después de saturarse la bajada. La sesión no conserva esos episodios.
Corrección `02770d8`: statusbar/toolbar reales (incluido rebar), pérdida de HWND
sin abandonar proceso, redescubrimiento y nuevo armado. Diez escenarios x64 `/W4 /WX`
locales PASS y [CI 49326966116](https://github.com/Cacheirez/eMule/actions/runs/49326966116) PASS. Los dos nuevos casos capturan tras
cerrar un diálogo transitorio y después de recrear la ventana principal.
CDB confirma el hilo GUI pausado en el segundo caso. Rotación/cotas, fallback,
identidad, progreso del historial y cierre siguen PASS. Paquetes y fuentes verificados;
actualización excluye EXE del cliente, configuración, Temp e Incoming.
**No se ha corregido ni aceptado el bloqueo HDD:** hace falta repetir con vigilancia
que permanezca activa. [Informe](CAPTURE_WINDOW_RECOVERY.md).



## Captura automática e historia GUI separada — PASS técnico

Observador `30b6e31`; empaquetador `8db85b9`. Cliente exacto `3024ad1`.
[CI 49173270749](https://github.com/Cacheirez/eMule/actions/runs/49173270749): **PASS**. Compilación x64 `/W4 /WX` local PASS.
Ocho escenarios propios: control, arranque lento, pausa, fallback ligero, dos capturas,
cuota insuficiente, timeout del escritor y cierre con espera. Identidad de dumps,
historia durante el escritor bloqueado, rotación/cotas y finalización normal: PASS.
CDB confirma el hilo GUI dentro de la pausa provocada. Cierre de ventana inválida
se excluye de las capturas. CRC, fuentes GPL (13), EXE/PDB del cliente sin cambios,
identidad del helper y guardia C: del lanzador: PASS. No se arranca eMule local ni K:.
**HDD/escalado PENDIENTE de Miguel; no se declara corregido.**
Detalles y límites: [STALL_CAPTURE.md](STALL_CAPTURE.md).


## Dump 10: pausa comunicada, ventana de diagnóstico insuficiente

Miguel comunica otra pausa de segundos y pérdida transitoria de escalado.
Dump 10 sí es `3024ad1`, GUID/PDB correctos; la extracción anidada del ZIP es válida.
GUI en GetProp dentro de idle MFC, sin duración de esa llamada demostrada.
El anillo de 8.192 eventos conserva solo **1,832 s** por la ráfaga de E/S.
Se observa hash de parte GUI de **334,519 ms**, incluido en FlushBuffer de 334,531 ms,
y ExtentValidation de **1.981,644 ms en worker**. No basta para explicar la pausa
completa ni confirmar un fallo DPI. Colas de escritura 0/0/0 al capturar,
payload 2,93 MiB, guarda abierta y tamaño/metadata sin trabajo pendiente en cinco
propietarios. No se convierte esta muestra en aceptación de UI/HDD.

**HDD NO ACEPTADO; causa de los segundos aún no localizada.** Siguiente recomendación:
captura automática acotada e historia GUI separada de E/S, con prueba sintética antes
de la reproducción K:. Informe [HDD_DUMP10_SIZE_WINDOW.md](HDD_DUMP10_SIZE_WINDOW.md).
Sin cambios del cliente ni otro binario; no se repite CI por este análisis documental.

## Quinto candidato: tamaño confirmado fuera de la ruta GUI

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

Sparse CI: PASS. PASS local previo de cinco suites MSVC 14.44 /W4 /WX.
Paquete/GUID/age/hashes PASS; HDD y matriz completa de errores MFC PENDIENTES.

## Dump 9: mejora real parcial, consulta de longitud en GUI

Miguel prueba `eMule-Prueba-Metadatos`: menos bloqueos y más breves, pero persisten.
Dump 9 identificado como `cb36760`, PDB correcto. GUI en espera de mensajes al
capturar; anillo de 24,756 s conserva dos GetLength en GUI de 3,258 y 4,148 s.
Metadata sin trabajos/errores pendientes en diez archivos y sin snapshots retenidos;
sus transacciones observadas se ejecutan en worker. IOCP conserva cota 32;
32 STATUS_PENDING, 32 locales y 2.924 entrantes. Dos finalizaciones tras 99,87 s
desde encolado, sin confundirlo con tiempo físico del dispositivo. Payload 67,55 MiB.
System disk 153 de disco 9, correlacionado con K:/USB, 266,555 s después del dump;
no demuestra la causa física de aquellas pausas. Informe
[HDD_DUMP9_METADATA_LENGTH.md](HDD_DUMP9_METADATA_LENGTH.md).

**Aceptación HDD NO CONSEGUIDA.** La mejora comunicada no invalida los PASS técnicos
anteriores ni convierte esta captura en validación general. Este bloque solo
analiza y documenta: sin código nuevo, sin binario nuevo y sin repetir CI.

## Cuarto candidato: metadata fuera de GUI

[CI 48822352710](https://github.com/Cacheirez/eMule/actions/runs/48822352710): **PASS**, fuente `cb36760675a3d9549788fffdfe09a1db2211e9b1`.
Cuatro suites nativas v141 (sync/payload, crecimiento, IOCP32 y metadata),
compilación referencia/candidato x64 Release y 33 comprobaciones TLS PASS.
Tres modos de arranque/cierre y 36 respuestas WM_NULL sin timeout en reposo;
el candidato crea una descarga sintética, guarda principal/backup idénticos,
cierra, vuelve a arrancar sin URI y el loader real restaura una descarga.
Segundo cierre correcto; .part de 0 bytes y formato 0xe0/hash esperados.
Perfil conflictivo, registro, asociaciones y autostart simulados preservados.
Firewall bloquea red; no hay transferencias ni prueba del HDD K:.

PASS local previo: cuatro suites MSVC 14.44 /W4 /WX. Fallos inyectados de
escritura/commit/reemplazo, orden, presupuesto, cola llena, pinning y drenaje.
No se extrapola a fallos completos de CPartFile, corte eléctrico ni aceptación HDD.
Paquete, GUID/age y hashes PASS. Ensayo real pendiente.

## Tercer candidato: 32 escrituras pendientes de finalización

**Dump 8: IO32 confirmado y bloqueo reproducido.** GUID/age de `6990c84` correctos;
máximo 32, lista 15 con estado kernel pendiente. El límite cumple, pero GUI espera
backup `.part.met` al crear una descarga (al menos 11 s). No depende de Preferencias.
Reintentos System disk 153 de la unidad K: correlacionada con disco USB 9, posteriores
a la captura. No se determina avería física; contadores CIM no disponibles.
Informe [HDD_DUMP8_IO32_METADATA.md](HDD_DUMP8_IO32_METADATA.md). Aceptación final
NO CONSEGUIDA. Análisis local y lectura de metadatos, sin nuevo código/build/CI.

Dump 7: identidad comprobada `1fc6257`, ruta K:\eMule-Prueba, PDB e6a031bf...
El proceso vivo consultado coincidía. Pila correcta: SetLength en recepción,
ajena a Preferencias. Es un estado del primer candidato, no una prueba IO32.
Los EXE de las tres carpetas coinciden por SHA con sus artefactos; IO32 sí está
instalado correctamente. Ensayo identificado de `6990c84` PENDIENTE, sin descartar
otros bloqueos comunicados. Informe [HDD_DUMP7_IDENTITY.md](HDD_DUMP7_IDENTITY.md).
No se ha cambiado ni recompilado la aplicación por este resultado.

Autorizado por Miguel tras los cuatro volcados. Contrato e implementación en
[BOUNDED_IOCP_CANDIDATE.md](BOUNDED_IOCP_CANDIDATE.md). PASS local MSVC 14.44,
/std:c++14 /W4 /WX /O2 /MT /Zi /DEBUG, `evidence/build/bounded-io01`: suites
sync/payload, crecimiento y pump IOCP de producción. 1.101 trabajos, máximo 32,
contenido de dos archivos, errores inyectados/cancelación real de pipe, productor
tardío sin wakes y drenaje. No es prueba completa de CPartFile/MD4/AICH bajo carga.
[CI 48769857626](https://github.com/Cacheirez/eMule/actions/runs/48769857626): **PASS**, fuente `6990c8459f403e6ba2ef72ef8c600234d8bce99d`.
Tres suites nativas v141 (sync/payload, crecimiento y pump IOCP), compilación
referencia/candidato x64 Release, TLS 33 comprobaciones; tres arranques/cierres
con código 0 y 36 respuestas WM_NULL en reposo sin timeout. Perfil conflictivo,
registro, asociaciones y autostart simulados preservados. Sin descargas/HDD real.

EXE/PDB emparejados por GUID/age y SHA-256 PASS. ZIP `eMule-Prueba-HDD-IO32-6990c84.zip`:
CRC, configuración, binarios y 12 archivos de fuentes GPL PASS. Prueba real del
nuevo candidato y cobertura integral de CPartFile bajo fallos siguen PENDIENTES.


## Segundo candidato: ampliación normal asíncrona

Dumps 3–6 aportados después: misma ejecución y PDB de `6b9f4df`, 175 s entre
extremos. GUI en backup de preferences.ini/estadísticas al cerrar Preferencias,
no en ampliación. Hasta 9.391 solicitudes en estado kernel pendiente; no confundir
con finalizaciones no atendidas. Guarda pausada a 121,57 MiB. Sync/growth inactivos,
sin errores. Hay progreso, pero espera prolongada en configuración y E/S muy lenta.
Informe [HDD_RESIDUAL_20261211.md](HDD_RESIDUAL_20261211.md). No se repite CI ni se
declara causa física única/aceptación. Dumps conservados privados, sin nuevo código.

Resultado real posterior de Miguel: se cuelga «muchísimas menos veces», pero
todavía aparece «No responde» y el contenido se muestra pequeño hasta recuperarse.
Es una mejora cualitativa comunicada, sin medida de frecuencia/duración ni aceptación
final. Captura visual coherente con ghosting/escalado; causa exacta no determinada.
El proyecto ya tenía EnableDpiAwareness=false y su manifest x64 no declara DPI;
no se cambió ese contrato en el candidato. Los dumps disponibles son del candidato
anterior: falta dump de `6b9f4df` durante la espera residual. No se repite CI ni se
modifica la presentación sin esa evidencia. No publicar la captura con nombres
de descargas; se conserva en su ubicación local aportada por Miguel.

Referencias: [window ghosting](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-disableprocesswindowsghosting)
y [escalado de aplicaciones DPI-unaware](https://learn.microsoft.com/en-us/windows/win32/hidpi/high-dpi-desktop-application-development-on-windows).
Estas referencias explican mecanismos posibles; no prueban por sí solas su causa
en esta captura ni sustituyen el dump del nuevo proceso.

Autorizado el 11-12-2026 tras el segundo dump. Implementación y contrato en
[ASYNC_GROWTH_CANDIDATE.md](ASYNC_GROWTH_CANDIDATE.md). Suites nativas locales
sync/payload y crecimiento PASS, MSVC 14.44 /std:c++14 /W4 /WX /O2 /MT /Zi /DEBUG,
`evidence/build/async-growth02`. Archivo sintético real e IOCP; contenido, puntero,
identidad, fallo de disco lleno inyectado y drenaje. No es una prueba HDD real.
[CI 48680454122](https://github.com/Cacheirez/eMule/actions/runs/48680454122): **PASS**, fuentes `6b9f4df52164fcac57221d137ee759260a13ee6c`. Compilación x64 Release referencia/candidato,
ambas suites nativas v141 (sync/payload y crecimiento), TLS 33 comprobaciones,
tres arranques/cierres con código 0 y 36 respuestas WM_NULL en reposo sin timeout.
Perfil conflictivo, registro, asociaciones y autostart simulados preservados.
No acredita comportamiento real con descargas en K:.

EXE/PDB emparejados por GUID/age y SHA-256: PASS. ZIP `eMule-Prueba-HDD-Resize-6b9f4df.zip`: CRC,
configuración, binarios y 12 archivos de fuentes GPL PASS. Se conserva la entrega
anterior y sus pruebas como históricas; prueba del WD e integridad eMule real PENDIENTES.


## Resultado real del 11-12-2026

Miguel informa de persistencia del problema: aceptación HDD **NO CONSEGUIDA**.
Dump exacto del candidato identificado por PDB y analizado localmente; anillo
recuperado y listas de escritura verificadas. Interfaz esperando mensajes al
capturar, mucha E/S pendiente. No prueba la causa de un bloqueo visual.
Informe y límites: [HDD_DUMP_20261211.md](HDD_DUMP_20261211.md).
Sin cambios de código ni repetición de pruebas automáticas válidas.

Segundo dump: Miguel precisa paradas breves de descargas. Hilo principal en
SetEndOfFile/CFile::SetLength dentro de recepción; aumento de 184.320 bytes.
La duración final de esa operación no se conoce. Guarda abierta a 18,82 MiB,
sync periódica inactiva/sin errores. La captura localiza otra ruta síncrona concreta;
no demuestra que sea la causa única de todas las paradas. Comparación y límites:
[HDD_DUMP2_20261211.md](HDD_DUMP2_20261211.md). No necesita otro dump genérico ahora.

## Candidato HDD portable nuevo

Alcance ampliado por Miguel: primera corrección acotada y cliente completo para
probar sin otra cuenta Windows. Código de aplicación final en `1fc6257`; build,
símbolos y smoke propios PASS. Los resultados históricos se conservan separados.
Pruebas nativas focalizadas locales MSVC 14.44 `/W4 /WX /O2 /MT /Zi /DEBUG`: PASS
en `evidence/async-sync-test-run09.log`, incluida guarda de recepción. Registrador
enabled/disabled también PASS tras el nuevo contador. Contrato y límites en
[ASYNC_SYNC_CANDIDATE.md](ASYNC_SYNC_CANDIDATE.md).

CI `48023921628`: test v141 detenido por C4307, overflow intencional de constante.
CI `48025728498`: detenido por C4309, truncamiento explícito de constante.
El caso de reloj usa ahora el tick esperado independiente `26904`, sin silenciar
avisos. Los intentos de compilación cancelados se sustituyen por la revisión final;
no acreditan un ejecutable entregable. CI `48028005995` pasó el test nativo v141 y
compiló la referencia; el candidato se detuvo por la declaración adelantada de
`CPartFile` ausente en PartFileWriteThread.h, corregida en `65fdf8f`.
[CI 48034932883](https://github.com/Cacheirez/eMule/actions/runs/48034932883): **PASS** sobre `1fc625798dd90a47077cbc478108301e9835f805`.
Compilación integral referencia/candidato x64 Release, test nativo v141 y TLS
33 comprobaciones, cero fallos. Tres arranques/cierres con código 0 y 36 respuestas
WM_NULL sin timeout en reposo. Candidato off/on conserva el perfil conflictivo,
modo HKCU, inicio automático y asociación simulados; rutas propias comprobadas.
Esto no mide rendimiento con descargas ni prueba el HDD real.

PE x64 y PDB emparejados por GUID/age y SHA-256 verificados localmente.
Paquete completo, CRC, configuración y 12 archivos de fuentes verificados: PASS. No se ha ejecutado ningún
candidato en K: ni se han modificado los temporales habituales.

## Evidencia histórica: diagnóstico anterior

Base intacta: `ac3d52eafd88e9f6d9e0c2204c6dbead18db750b`.
Rama: `modernization/async-download-io`; [PR #1](https://github.com/Cacheirez/eMule/pull/1)
en borrador, sin fusionar y contra `v0.72a`.

**Fase 0 completada técnicamente; fase 1 en curso.** El 08-12-2026 Miguel autoriza
pruebas técnicas aisladas hasta necesitar la reproducción con su HDD.
F1-SMOKE se ejecuta en runner efímero, sin acceso al perfil habitual ni descargas.
TLS funcional PASS en CI `47972625200`, fuente de tests `f2fb408`: 33
comprobaciones, cero fallos. Fixture independiente con MSVC v143; aplicaciones
v141 del run original recuperadas y comprobadas por SHA-256, sin reconstrucción.
Smoke completo PASS: [CI 47974082220](https://github.com/Cacheirez/eMule/actions/runs/47974082220),
tests `473542d`, aplicaciones exactas `ac1a688`. Imagen Windows-2022
`20261129.381.1`, Python 3.12.10. Sin descargas ni acceso al perfil del usuario.

| Modo | Primera respuesta (ms) | Máximo WM_NULL en reposo (ms) | Cierre (ms) |
|---|---:|---:|---:|
| Referencia reconstruida | 809.725 | 3.700 | 120.604 |
| Candidato diagnóstico desactivado | 474.092 | 12.293 | 106.433 |
| Candidato diagnóstico activado | 477.850 | 13.182 | 104.632 |

12 muestras por modo, cero timeouts de reposo y cero timeouts de inicialización;
tres cierres con código 0, preferencias guardadas en config aislado y Temp/Incoming
de prueba comprobados, sin archivos de descarga. Red bloqueada por ejecutable,
perfil HKCU efímero forzado a directorio del EXE. Son datos de un smoke sin carga:
no permiten atribuir sobrecoste del registrador ni aceptar latencia bajo descargas.
La primera respuesta incluye creación/inicialización; no es una muestra de clic.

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
| Sonda GUI | PASS sobre ventanas reales ocultas de CI | 36/36 WM_NULL; HWND y PID comprobados. Sin aceptación visual ni carga HDD |
| Puente TLS Windows | PASS funcional aislado | PEM/DER, rutas á/漢/字, contenido de certificados/claves, contraseña válida/incorrecta/ausente, archivo vacío/inválido/ausente y ruta nula; equivalencia con API estrecha sobre los mismos bytes |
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
| CI 47970104958 / c8ca5ae | El test usaba una API retirada en TLS 4.2 | Aserción adaptada; compilación local v143 /W4 /WX PASS |
| CI 47971934168 / b642b0a | /WX del test afectaba también al adaptador original | Objetivos separados: receta original de biblioteca y /W4 /WX para el test nuevo |
| CI 47972276172 / 9ec9020 | El test comparaba dos privadas mediante check_pair | La API exige pública/privada; comparación de DER público canónico; 33 comprobaciones PASS en f2fb408 |
| CI 47972625200 / f2fb408 | TLS PASS; proceso baseline vivo sin MainWindowHandle | Diálogo #32770 encontrado mediante EnumWindows con PID propio en 5b310d4 |
| CI 47973167612 / 5b310d4 | Primera muestra agotó 500 ms; siguientes 11 respondieron | Inicialización separada de reposo y registrada, sin ocultar el timeout original |
| CI 47973560254 / dcd9c7d | Reposo respondía; cierre no validado | Fixture UTF-16 incompatible con CIni::Load (fgets/CStringA). ASCII sin BOM y WM_CLOSE asíncrono; smoke completo PASS en 473542d |

CI `47969679191` cancelada al corregir la inicialización de threading del test;
`47971934058` cancelada por reconstrucción redundante. No se repite el build de
la aplicación: las fuentes de srchybrid, el puente TLS y el lock siguen iguales
a `ac1a688`; el workflow rápido exige esa igualdad y los hashes conocidos.
El artefacto original caduca a los siete días: después hay que compilar de nuevo
y fijar run/hashes explícitos, sin recurrir a binarios desconocidos. El workflow
completo sigue disponible para construir y ejecutar el smoke desde fuentes.

El entorno local sigue sin MFC/v141_xp por falta de elevación; esto no impide
recuperar la compilación validada en CI. Logs, ZIP y resultados generados se
conservan localmente e ignorados. La referencia reconstruida incluye el puerto
de dependencias: no se presenta como binario oficial ni equivalencia funcional.

Se han arrancado exclusivamente las tres variantes de prueba en CI efímera.
Las ejecuciones anteriores al INI correcto no acreditan un perfil configurado ni
rendimiento de arranque: el lector no podía interpretar las opciones UTF-16.
No se ha confirmado la causa de
la congelación, respuesta bajo carga <100 ms, ausencia de pausas >500 ms durante descargas, igualdad de
throughput ni ausencia de corrupción. Compilación y pruebas aisladas no acreditan
aceptación real. La siguiente tarea única está en ROADMAP.md:
primera reproducción en el HDD de Miguel; el smoke aislado ya está superado.
