# Preferencias fuera de GUI y capturas por episodio — en validación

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

Native preferencias: PASS local /W4 /WX (fallos por etapa, escritura corta/cero,
identidad, backups, GUI con Close bloqueado y Stop drenando trabajo activo).
Build completo, pruebas CIni/propietario en cliente aislado, recuperación y
observador de once escenarios: PENDIENTES. No hay candidato nuevo entregable aún.
