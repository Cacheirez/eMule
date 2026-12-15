# Preferencias fuera de GUI y capturas por episodio — PASS técnico; HDD pendiente

Autorizado por Miguel el 15-12-2026. Fuente: dos capturas de la misma pausa en
NtClose/fclose de preferences.dat.tmp, desde Save/OnDestroy. Otras tres pausas
sin pilas; no atribuirlas sin evidencia ni afirmar resuelto el HDD/escalado.

La GUI conserva CIni y los globals. Captura bytes independientes; el trabajador
solo recibe rutas, bytes, modo de identidad/directorio. No llama thePrefs.Save.
INI conserva líneas/orden/claves desconocidas, ANSI/UTF-8 existentes y CRLF;
shareddir.dat conserva BOM y UTF-16LE; preferences.dat conserva tamaño/identidad.
La validación de identidad, lectura, escritura, flush, cierre, backup y reemplazo
se realizan fuera de GUI. Identidad válida evita reescribir el dat sin necesidad.

Un solo trabajo activo, hasta ocho destinos y 32 MiB de snapshots retenidos;
máximo 16 MiB por archivo, más hasta 16 MiB transitorios al serializar o preparar
un reintento. El pendiente más reciente del mismo destino sustituye
al anterior aún no admitido; el activo permanece inmutable. Orden según captura.
No se espera a disco en Save normal. Las estadísticas periódicas usan un CIni
en memoria, con los contadores aún calculados por su propietario. Categorías
se reconstruyen sin borrar primero el archivo anterior. Directorios se crean en
el trabajador. Errores se publican en GUI y conservan el snapshot fallido salvo
que exista uno más nuevo del mismo destino. Reintento explícito y barrera de cierre.

Se escribe un temporal completo, se hace FlushFileBuffers y se cierra, se conserva
el principal anterior como .bak y se reemplaza con WRITE_THROUGH. Fallos antes
del reemplazo no destruyen el principal. Un temporal completo puede recuperarse
si falla el reemplazo. Al inicio se admite .bak si un INI principal no se puede
abrir, y backup binario si preferences.dat no se puede leer completo. No se
adopta automáticamente un temporal de resultado incierto. Reset/restauración de
estadísticas y cierre son barreras explícitas; la carga inicial sigue siendo E/S
síncrona deliberada. No se cambian formatos/protocolos ni MD4/AICH/ICH/IOCP.

El cierre captura antes de destruir estado, drena y permite un reintento acotado;
si falla avisa explícitamente, conserva archivos de recuperación y no anuncia
éxito. Un error no detiene la salida del proceso indefinidamente. Los contadores
de etapas y scope PreferencesIO permiten localizar esperas en futuras capturas.

El observador permite un intento por episodio. Tres respuestas consecutivas
rearman la segunda captura; una pausa persistente no consume ambas. Conserva
máximo dos intentos por sesión, cuotas, NVMe, escritor aislado y cierre normal.

Native preferencias: PASS local /W4 /WX (`preferences-native04`) (fallos por etapa, escritura corta/cero,
identidad, backups, GUI con Close bloqueado y Stop drenando trabajo activo).
Cliente `a4e1fae`: [CI 49568250328](https://github.com/Cacheirez/eMule/actions/runs/49568250328) **PASS**.
Siete suites nativas, TLS33, tres modos de arranque/cierre (36 WM_NULL), metadata,
finalización íntegra de 64 KiB (8 respuestas) y MD4/AICH/ICH: PASS. Producción
Preferencias: GUI durante Close bloqueado, 100 snapshots/coalescing, revisiones y
escritor concurrente, errores/reintento, claves UTF-8, identidad y restauración de
estadísticas: PASS. Reinicio con binario truncado e INIs ausentes recupera backups,
conserva identidad y backup completo, responde a 6 sondeos y cierra: PASS.
Escalares finales: generation101, backup1, unknown_length2, Unicode225/937.
EXE/PDB GUID/age y SHA de los procesos probados coincidentes. Casos anteriores
fallidos/cancelados son históricos, no candidatos cualificados.
Observador `404c300`, repinado al cliente exacto: once escenarios locales y
[CI49570990675](https://github.com/Cacheirez/eMule/actions/runs/49570990675) PASS.
Una pausa persistente consume una captura; dos episodios separados consumen dos.
Cuotas, timeout, cierre, identidad, señuelo y reemplazo de ventana: PASS.
HDD/escalado aún pendientes. No se ha ejecutado eMule localmente ni escrito en K:.


## Coordinación de vistas y revisión previa a CI

Los otros escritores CIni de preferences.ini/statistics.ini comparten el estado
en memoria mediante vistas: planificador, columnas, servidor web y estadísticas.
La exclusión protege solo memoria; el servicio de disco nunca recibe ese CIni.
Cada modificación incrementa una revisión. Aceptar un snapshot solo limpia la
marca dirty si no hay una revisión posterior, evitando perder cambios durante
la admisión. Los tres WriteProfileInt de columnas/resultados se encaminan a la
misma caché. Los lectores de recuperación/categorías no guardan al destruirse.
La barrera final captura también ajustes de componentes destruidos después del
primer Save de cierre; desregistra la caché tras detener sus usuarios.

La revisión detectó ERROR_ALREADY_EXISTS propagado incorrectamente al asegurar
un directorio ya existente: corregido y añadido al native03 PASS. Se canceló la
compilación obsoleta 49558680801; no es un cliente cualificado. El primer validador
del observador clasificaba episodes también como replacement: corregido el
selector; se mantienen ambas aserciones y se reutilizan los once procesos/capturas
ya producidos. Validación local de esos once escenarios: PASS, sin regenerarlos.
El cliente completo con estas correcciones aún requiere CI.


CI observador 49560950643 terminó los once casos pero no confirmó dos capturas
en episodes. El fixture usaba un segundo bloqueo a tiempo fijo; la ejecución
local muestra al primer escritor aún ocupado al comenzar ese bloqueo. En un
host más lento puede perderse la ventana disponible. Se sincroniza el segundo
bloqueo con el resultado del primer escritor y 2,5 s de respuesta; se comprueba
además que el fixture produjo realmente dos pausas. Regla real y cuotas intactas.
El workflow conservará CSV/JSON exclusivamente sintéticos también ante fallo,
sin binarios ni dumps. Pendiente comprobar la nueva ejecución, no dar PASS al CI fallido.


CI cliente 49560950565 compila y pasa suites nativas, TLS, arranque/cierre,
metadata, finalización íntegra y MD4/AICH/ICH. El autoensayo de Preferencias sale
con código 9 (generaciones/clave no ASCII). El fixture usó WriteStringUTF8 para
producir á/Ω, pero ese helper legacy usa CStringA/ACP, no UTF-8, sin cambios por
esta rama. La expectativa no es portable entre páginas de códigos. Se introduce
la clave desconocida como bytes UTF-8 explícitos C3 A1 CE A9 y se conserva la
aserción de recuperación Unicode. Se añaden escalares del fixture al log de CI
para distinguir generaciones, backup y codificación si vuelve a fallar. No se
cambia el codec existente ni se marca PASS al ensayo fallido. Nueva CI pendiente.


CI 49564024497 vuelve a detenerse en 9, con nuevos escalares: generation=101,
backup=1, unknown_length=0. Coalescing y backup sí progresan; el valor se elimina
al cargar. CIni::Load comparaba char con signo <= espacio: los bytes altos de un
valor UTF-8/ANSI se trataban como blancos iniciales. Se corrigen esas dos
comparaciones a unsigned char, conservando el tratamiento de ASCII y los bytes
no ASCII. No se recodifica el archivo ni se rebaja la aserción de á/Ω. La corrección
requiere nueva CI; el ejecutable anterior no se entrega como cualificado.


La recuperación binaria distingue principal completo de uno truncado: si no
contiene la estructura completa, no reemplaza el .bak válido por esos bytes
incompletos antes de regenerar el principal. Native04 /W4 /WX PASS añade fallo
forzado de Replace durante esa recuperación: conserva principal truncado, backup
completo y temporal; el reintento restaura el principal sin perder el backup.
El ensayo de reinicio también exigirá backupPreserved. Se cancela la compilación
obsoleta 49567528071 para cualificar conjuntamente esta protección y el parser.

## Entrega final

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
