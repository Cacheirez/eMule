# Plan y control operativo

## Siguiente tarea única

**PUBLICACIÓN AUTORIZADA POR MIGUEL EL 11-12-2026:** publicar el informe técnico y
su relevo; nunca dumps, capturas ni datos de descargas. La autorización expresa
resuelve el rechazo anterior de auto-review. Se conservan originales y logs en local.

**F2-PART-HASH-HDD — ENSAYO Y ANÁLISIS COMPLETADOS EL 15-12-2026, HDD NO ACEPTADO:**
cliente `34f477c` correcto; 43 min 28 s, 5.089 sondeos/76 sin respuesta, cuatro
episodios y dos dumps del primero. Ambos GUI en NtClose al cerrar
preferences.dat.tmp desde CPreferences::Save/OnDestroy. Otras tres pausas sin pila.
Lectura/hash de 6,544 s observada en trabajador, fuera de GUI. IOCP pico32;
80,5 MiB y guarda de recepción pausada, sin errores registrados en campos revisados.
[Informe y límites](HDD_HASHES_PREFS_CLOSE.md). Sin cambios del cliente ni nuevo build.

**F2-PREFS-SNAPSHOT — COMPLETADO TÉCNICO; HDD PENDIENTE:**
Autorizado el 15-12-2026: guardado de Preferencias fuera de GUI, recuperación,
errores y cierre seguro; capturas de pausas distintas y paquete completo para K:.
Cliente `a4e1fae`, CI49568250328 PASS: siete suites nativas, TLS33, tres modos,
metadata, MD4/AICH/ICH/finalización y recuperación de preferencias con backups.
EXE/PDB coinciden con los procesos probados. Observador `404c300` repinado al
cliente exacto: un intento por pausa, segunda tras tres respuestas consecutivas.
Once escenarios locales/CI49570990675 PASS. ZIP completo verificado y fuentes GPL
conservadas; [entrega vigente](BUILD_ARTIFACTS.md). No arrancar eMule localmente
ni escribir en K:. No cambiar DPI ni contrapresión.
[Contrato y límites](ASYNC_PREFERENCES_CANDIDATE.md).

**F2-PREFS-HDD — BLOQUEO REPRODUCIDO; USO HABITUAL PENDIENTE:**
Miguel comunicó primero una prueba sin fallos y después otra pausa con pérdida
aparente de escalado. El nuevo dump confirma cliente a4e1fae, PDB GUID/age exactos,
17 hilos. GUI: NtClose → GetCompressedFileSizeW → GetDiskFileSize →
GetRealFileSize → GetInfoSummary → OnLvnGetInfoTip. Es una consulta del tamaño
ocupado en disco al generar el tooltip de una descarga. Preferencias y metadata
esperan trabajo; otro trabajador está cerrando la validación de extensión.
Registrador desactivado: no hay historial para medir duración ni todos los episodios.
No se demuestra un cambio real de DPI ni un fallo del disco/driver.

**SIGUIENTE TAREA ÚNICA — F2-DISK-USAGE/NORMAL, AUTORIZADO POR MIGUEL, EN CURSO:**
Sacar la consulta de espacio ocupado de GUI, revisar demás usos, pruebas técnicas
y paquete completo sin observador que conserve perfil y descargas. Implementación:
snapshots de solo lectura con un trabajador/32 solicitudes, caché informativa
caducable y cancelable, desconocido como ?, nunca cero ficticio. Tooltip,
Propiedades y categorías no consultan disco. Planificación usa extensión confirmada
y datos pendientes; no usa la caché. Conversión conserva consulta en su trabajador.
Native nuevo PASS local /W4 /WX (10.000 lecturas GUI con cierre bloqueado, cola,
renombrado/cancelación, error/reintento, Stop, sparse y presupuesto conservador).
Pendiente CI integral y build normal sin portable-test, ensayo con perfiles
sintéticos de tres ubicaciones y portable explícito, identidad/recarga y paquete.
Las diez descargas actuales están en el perfil local de Preferencias. Conservar
esa carpeta mediante marcador emule.portable, sin alterar HKCU ni importar el
perfil antiguo. No arrancar el cliente localmente ni modificar el perfil real. Entrega habitual
pendiente de esos PASS; PR #1 continúa en borrador, sin fusionar.
[Contrato y límites](ASYNC_DISK_USAGE.md). Primera revisión útil: CI y paquete.

**F2-PART-HASH — COMPLETADO TÉCNICO, CONGELACIÓN GLOBAL AÚN PRESENTE:**
lectura/cálculo fuera de GUI, MD4/AICH/ICH y cierre conservados. Cliente `34f477c`
CI49402193027 PASS; helper `435ebab` local/CI49405238994 PASS. Paquete conservado
como versión probada, sin dar aceptación global. PR #1 en borrador, sin fusionar.

**F2-STALL-RESULT — ANÁLISIS COMPLETADO, HDD NO ACEPTADO:** prueba real de Miguel
con observador actualizado, 14-12-2026 17:11–17:27 Madrid: 1.810 sondeos, 115 fallidos,
dos dumps completos y cierre normal. En ambos la GUI está en ReadFile para
HashSinglePart; uno desde temporizador y otro desde WriteToBuffer/OnReceive.
Lectura/hash en curso al menos 1,281/2,901 s al último evento, colas IOCP 28/20,
pico 32, payload 18,34/30,36 MiB con guarda abierta. Sin errores ni metadata/tamaño
pendientes en esas muestras. Historial con intervalos hasta 15,708 s entre primer
timeout y respuesta; no todos tienen pila. La recepción GUI queda detenida en la
verificación: mecanismo compatible con los ceros globales comunicados por Miguel.
No prueba fallo de red/driver ni explica por sí solo el escalado. Reporte publicado
sin dumps/capturas/datos de descargas; cliente `3024ad1` sin cambios ni CI repetida.

**F2-STALL-REPRO2 — ENSAYO REAL COMPLETADO, OBSERVADOR VÁLIDO:** selección estable,
historial continuo, ambas capturas correctas y cierre solicitado. Resuelve la falta
de evidencia de la sesión corta previa. El cliente sigue sin aceptación de HDD.

**F2-STALL-WINDOW — COMPLETADO TÉCNICO, REAL PENDIENTE:** la sesión del 14-12-2026
solo cubre 2,658 s y termina por ventana desaparecida, sin dumps. Miguel comunica
dos pausas con recuperación automática y velocidad 0 de todos los archivos tras
saturarse la bajada: aún sin correlación técnica. Se corrige el observador: marcadores
reales de la ventana principal, toolbar anidada, búsqueda/rearmado tras perder HWND,
mismo PID. Fuente `02770d8`, diez escenarios locales y CI 49326966116 PASS; CDB y
paquetes completos/actualización verificados. Cliente `3024ad1` sin cambios. Informe
`docs/CAPTURE_WINDOW_RECOVERY.md`. No se atribuye el bloqueo a DPI/IOCP sin captura.

**F2-STALL-CAPTURE — COMPLETADO TÉCNICO:** alcance autorizado el 13-12-2026.
Observador externo `30b6e31`, empaquetador `8db85b9`, cliente `3024ad1` sin cambios.
Historial GUI rotativo independiente, captura PSS acotada al PID/HWND propio y NVMe,
con cierre normal separado. Ocho escenarios sintéticos, rotación/cotas y CDB PASS;
CI independiente 49173270749 PASS. ZIP completo y fuentes GPL verificados localmente.
Contrato, límites y entrega en `docs/STALL_CAPTURE.md`. No se da por resuelto el HDD
ni el escalado y no se inicia una corrección de DPI/hash sin la nueva evidencia.

**F2-LENGTH-HDD / DUMP10 — ENSAYO Y ANÁLISIS COMPLETADOS, NO ACEPTADO:** Miguel
comunica otra pausa de segundos y pérdida transitoria de escalado. Dump 10 sí es
`3024ad1`, símbolos emparejados. GUI en GetProp dentro de idle MFC, sin duración
demostrada; anillo de solo 1,832 s, insuficiente para reconstruir aquella pausa.
Se observa hash de parte GUI de 335 ms y tamaño en worker de 1,982 s; no se atribuye
con ello la pausa completa ni el DPI. Al capturar, colas IOCP vacías y sin tamaño/
metadata pendientes. Informe publicado sin dump/capturas. Cliente sin cambios,
sin otro binario ni CI repetida. La siguiente tarea mejora evidencia de la pausa.

**F2-LENGTH — COMPLETADO TÉCNICO:** contrato e implementación autorizados el
12-12-2026. Fuente `3024ad1`, CI `48986401284` PASS; cinco suites nativas, cliente
aislado y fixture completo con hash/validación/traslado/cierre comprobados.
Extensión confirmada, sobrelongitud/corrección quiescente, errores y drenaje;
paquete completo, EXE/PDB y fuentes verificados. No equivale a aceptación HDD
ni a toda la matriz de errores MFC. Contrato `docs/ASYNC_EXTENT_CANDIDATE.md`.
La carga/importación conserva su barrera explícita y siguen otras rutas de disco
síncronas. Sin escrituras automáticas en K: ni cambios del perfil habitual.

**F2-METADATA-HDD / DUMP9 — ENSAYO Y ANÁLISIS COMPLETADOS, MEJORA PARCIAL:**
Miguel comunica menos bloqueos y más breves, pero persisten. Dump 9 sí es
`cb36760`, símbolos emparejados. GUI en GetMessage al capturar; anillo conserva
dos consultas GetLength en GUI de 3,258 y 4,148 s. Metadata ya fuera de GUI,
inactiva al capturar; IOCP 32 pendientes, sin errores de aplicación registrados.
Evento disk 153 de disco USB 9 = K: posterior en 266,555 s, sin atribución causal
de las pausas a una avería física. Informe publicado sin dump ni capturas.
Código sin cambios, sin otro ejecutable ni CI repetida; aceptación NO CONSEGUIDA.

**F2-METADATA — COMPLETADO TÉCNICO:** alcance autorizado el 11-12-2026; snapshots
`.part.met`/backups fuera de GUI, creación inicial protegida, errores/reintento,
cancelación/finalización y drenaje seguro. Fuente `cb36760`, CI `48822352710` PASS,
cuatro suites nativas y creación/recarga real sintética comprobadas. Paquete
completo, EXE/PDB y fuentes verificados. No equivale a aceptación HDD ni a
cobertura integral de CPartFile bajo fallos. Contrato `docs/ASYNC_METADATA_CANDIDATE.md`.
INI, creación .part y otras consultas de disco siguen con sus rutas anteriores.

**F2-IO32-HDD — BLOQUEO REPRODUCIDO, NO ACEPTADO:** dump 8 sí es `6990c84` y su
PDB correcto. Máximo 32 y 15 solicitudes pendientes al capturar: la cota funciona.
GUI en CopyFile de `.part.met.bak` al crear otra descarga, no en Preferencias ni
ampliación; espera registrada al menos 11 s. En System hay reintentos disk 153
del disco USB 9 = K: a los 63 y 227 s posteriores a la captura. No prueba defecto
físico único; contadores CIM no disponibles. Separar respuesta GUI de latencia USB.
No hace falta otro dump genérico. Código sin cambios, sin otro ejecutable ni CI
repetida. Lecturas de instalación/eventos/disco solamente; ningún test de carga K:.

**F2-IOCP COMPLETADO TÉCNICO:** contrato, límite 32, progreso, errores y drenaje
implementados y comprobados. Fuente `6990c84`, CI `48769857626` PASS; EXE/PDB y paquete
completo verificados. Informe técnico publicado con autorización expresa, sin
dumps ni capturas. No se ha modificado el guardado INI ni su ubicación; tampoco
se ha aceptado el resultado real. Contrato `docs/BOUNDED_IOCP_CANDIDATE.md`.

**F2-RESIDUAL-DUMP COMPLETADO:** hilo GUI en backup INI al cerrar Preferencias:
primero preferences.ini, después statistics.ini, en K:. Sync/growth inactivos y
sin errores. Existe progreso entre capturas; no afirmar una única espera continua.
No atribuir la causa al DPI ni al servicio de tracking por nombres de exports.
Evaluar por separado configurar almacenamiento aislado de config en NVMe, como
el perfil habitual, manteniendo temporales K:; no cambiar el perfil habitual.
No hace falta más dump genérico de este estado. Código sin cambios, sin nuevo
binario ni CI repetida; aceptación pendiente. No iniciar toda la persistencia async.

**F2-RESIZE-FIX COMPLETADO TÉCNICO:** contrato e implementación autorizados por
Miguel el 11-12-2026. Fuente `6b9f4df`; CI `48680454122` PASS, símbolos y paquete
completo verificados. Crecimiento normal fuera de recepción, datos retenidos hasta
admisión segura y errores mediante la ruta existente. Preasignación completa
opcional y sparse conservan sus rutas; no hay aceptación HDD todavía.

**F2-DUMP COMPLETADO:** Miguel precisa descargas detenidas brevemente y aporta
segundo dump. Esta captura sí encuentra GUI en SetEndOfFile dentro de recepción
de paquetes: ampliación de 184.320 bytes; duración final desconocida. Payload
18,82 MiB, guarda abierta, sync periódica inactiva y sin errores. Primera captura:
acumulación de miles de escrituras, GUI en GetMessage. Son procesos distintos.
Informes `docs/HDD_DUMP_20261211.md` y `docs/HDD_DUMP2_20261211.md`.
No hace falta más captura genérica para localizar esta ruta. Código sin cambios;
candidato no aceptado. Dumps y logs completos privados, fuera de GitHub.

**F2-SYNC-CANDIDATE COMPLETADO TÉCNICO:** fuente `1fc6257`, CI `48034932883`
PASS (compilación, test nativo, TLS, arranque/cierre y perfil conflictivo).
Sync periódica fuera de GUI, guarda de admisión payload 128/64 MiB y modo portable.
Paquete completo con recursos oficiales, símbolos emparejados y fuentes GPL;
CRC y hashes verificados. Las pruebas automáticas no usaron K: ni descargas habituales.
El ensayo real de Miguel comunica persistencia del problema; no se acepta el
candidato. Otras rutas de disco continúan siendo síncronas. Análisis en F2-DUMP.

Relevo anterior: **F1-REPRO — PREPARADO, PENDIENTE DEL HDD DE MIGUEL:** reproducir el bloqueo con
datos sintéticos y configuración aislada; obtener una primera captura y analizarla
antes de repetir comparaciones. Procedimiento en `docs/HDD_REPRO.md`. Es el límite
de la autonomía autorizada el 08-12-2026; no se ha usado su HDD ni su perfil habitual.
F1-SMOKE COMPLETADO TÉCNICO: CI `47974082220`, tests `473542d`, aplicaciones
exactas de `ac1a688`. TLS 33/33; tres arranques/cierres normales, 36 respuestas
WM_NULL sin timeout en reposo y rutas aisladas comprobadas. No acredita carga HDD.
F0-BUILD está COMPLETADO TÉCNICAMENTE: CI `47963037917`, fuente `ac1a688`, ambas
variantes x64 Release con PDB emparejados. Tag y ZIP oficial intactos. Relevo y
hashes en `docs/BUILD_ARTIFACTS.md`; el PASS de compilación no es aceptación real.

## Estado a 11 de diciembre de 2026

| Bloque | Estado | Resultado / dependencia |
|---|---|---|
| F0-BASE | COMPLETADO | Tag, rama de desarrollo y binario oficial independiente conservados |
| F0-BUILD | COMPLETADO TÉCNICO | CI verde, seis dependencias fijadas, puente TLS y EXE/PDB de ambas variantes |
| F1-STATIC | COMPLETADO focalizado | Cadena GUI, IOCP, persistencia, hashes y caché; comparación 0.60d/0.70a/0.70b/0.72a |
| F1-INSTRUMENT | INTEGRADO Y COMPILADO | Registrador nativo probado y símbolos presentes; funcionamiento/medidas reales pendientes |
| F1-SMOKE | COMPLETADO TÉCNICO | TLS funcional y referencia/candidato off/on en runner efímero, sin descargas |
| F1-REPRO | PREPARADO, REQUIERE HDD DE MIGUEL | Primera captura sintética HDD; NVMe/comparaciones adicionales según evidencia |
| F2-FIX | CANDIDATO NO ACEPTADO EN HDD | Persistencia comunicada; dump analizado, síntoma exacto por precisar |
| F3-OPTIMIZE | PROPUESTO | Agrupación, límites y control de flujo según medidas |
| F4-ACCEPT | PENDIENTE | Matriz completa, sin umbrales acreditados todavía |

El fork es `Cacheirez/eMule`. La fuente del ejecutable comprobado es
`3024ad1`, publicada en la [PR #1](https://github.com/Cacheirez/eMule/pull/1),
abierta en borrador y sin fusionar. Base de la PR: **`v0.72a`**, SHA `ac3d52e`;
`master` del fork apunta a una versión anterior (`88a8c8f`) y permanece intacta.
La copia de trabajo aislada conserva los cambios y evidencia local; no se ha
modificado el checkout de OpenFodder ni el clon del usuario.

## Próximos pasos ordenados

1. **F2-PART-HASH — PROPUESTO, SIGUIENTE ÚNICO:** separar solicitud/cálculo/aplicación
   de la verificación de partes, con lectura/posición propias en trabajador acotado.
   Depende del análisis ya completado; no de más capturas manuales.
2. **F2-PART-HASH-TEST — PROPUESTO, DEPENDE DE 1:** comprobar hashes, corrupción,
   AICH/ICH, generaciones obsoletas, cola llena, errores/lecturas cortas y cierre;
   GUI receptiva con una lectura bloqueada y cliente aislado integrado.
3. **F2-PART-HASH-HDD — PROPUESTO, REQUIERE MIGUEL TRAS 2:** nuevo ejecutable completo
   con el observador ya válido. Solo entonces repetir en K: para comparar respuesta,
   progreso y recuperación; las pruebas técnicas no sustituyen esa aceptación.
4. **F4-ACCEPT — PROPUESTO:** ampliar errores reales, recuperación, variantes de
   filesystem y redes antes de aceptación general; los tests no cubren esa matriz.

Siguiente acción recomendada: F2-PART-HASH. Las dos pilas y el historial localizan
una espera síncrona concreta que puede retirarse de GUI; aumentar escrituras o tocar
DPI/driver no aborda esa ruta. Alcance y garantías propuestas en el informe. No se
modifica el cliente dentro del análisis pedido. PR #1 sigue en borrador, sin fusionar.
