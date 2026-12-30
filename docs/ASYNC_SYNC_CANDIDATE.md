# Primera corrección HDD: sincronización periódica fuera de GUI

## Alcance autorizado

El 08-12-2026 Miguel pide un cliente completo sencillo de probar, sin otra cuenta
Windows. Sus rutas habituales son `K:\emule` y `K:\emule\temp`. Se prepara un
candidato con una corrección acotada y configuración portable independiente;
no se modifica ni se ejecuta la instalación habitual durante el desarrollo.
La comparación HDD/NVMe acota el síntoma al almacenamiento; aún no prueba que
la sincronización periódica sea la única operación dominante.

## Contrato de sincronización

En la base, `CPartFile::Process` llama a `FlushFileBuffers` en GUI 31 segundos
después de marcar datos escritos como pendientes de sincronización. El candidato
entrega ese intervalo de **escrituras ya completadas y retiradas** a un trabajador
independiente. El escritor IOCP conserva su secuencia y no espera a ese trabajador.
Es necesario separarlos: ejecutar el flush bloqueante dentro del consumidor IOCP
detendría también la retirada de escrituras y agravaría la acumulación de búferes.

`AsyncFileSync.h` contiene un solo trabajador nativo de baja prioridad y un FIFO
de como máximo 32 solicitudes, incluyendo la activa. Cada archivo mantiene una
sola solicitud. La admisión recorre los archivos por turnos después del proceso
normal de descargas; una cola llena conserva la marca pendiente y no favorece
indefinidamente los primeros 32 archivos. No cambia la prioridad de las descargas.

La solicitud duplica el handle de datos ordinario `m_hpartfile`, con permiso de
escritura. **No duplica el handle asociado al IOCP**, no comparte un `CPartFile*`
con el trabajador y no usa un nombre de archivo que pueda cambiar entretanto.
El duplicado se cierra antes de publicar el resultado; la solicitud puede
sobrevivir a su propietario sin retener su memoria. Las operaciones de Windows
mantienen la identidad del archivo duplicado y sincronizan sus datos en caché:
[DuplicateHandle](https://learn.microsoft.com/en-us/windows/win32/api/handleapi/nf-handleapi-duplicatehandle),
[FlushFileBuffers](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-flushfilebuffers).

Al aceptar se conserva el intervalo anterior dentro de la solicitud. Los bytes
retirados después abren un intervalo nuevo. Un éxito no borra ese intervalo nuevo;
un error restaura el más antiguo, se comunica en el hilo propietario y deja el
archivo en error. Cola llena no equivale a error ni a sincronización realizada.
Errores de recursos/handles no se silencian ni provocan fallback síncrono en GUI.

El trabajador nativo no ejecuta MFC. La comunicación de errores se consulta desde
el temporizador propietario y al cerrar. La aplicación drena el trabajo aceptado
antes de desmontar IOCP; no fuerza la terminación de un hilo dentro de E/S.

## Finalización, cancelación y cierre

El handle de datos abierto por MFC no comparte borrado. Por eso el trabajador
**ya existente** de finalización espera a la sincronización antes de cerrar o
renombrar el archivo y sincroniza los datos finales. Si falla, comunica el fallo
sin marcar el archivo terminado. El relevo fallido libera el mutex antes de
notificar a GUI y conserva la operación activa hasta consumir esa notificación.

Cancelar una descarga con sincronización activa usa `m_bDelayDelete`, igual que
otras operaciones de archivo existentes: aplaza el borrado y mantiene la GUI
operativa. El duplicado debe estar cerrado antes del borrado. Cerrar la aplicación
sí espera al trabajo aceptado; no se promete un timeout de cierre si el controlador
del dispositivo no devuelve la llamada. Desconexión USB y recuperación reales
siguen pendientes de pruebas específicas.

## Cliente portable de prueba

`EmulePortableTest=true` define `EMULE_PORTABLE_TEST_BUILD` solo para el candidato.
El EXE fuerza configuración junto a sí mismo incluso si existe otro perfil y
`HKCU\Software\eMule\UsePublicUserDirectories` vale 0. No escribe ese selector,
no quita/cambia el inicio automático habitual ni registra asociaciones ed2k.
La referencia exportada del tag sigue compilándose sin ese comportamiento.

El paquete reutiliza los recursos, idiomas, listas públicas y licencias del ZIP
oficial verificado. Solo sustituye el ejecutable y añade símbolos, fuentes,
configuración nueva y un CMD que activa el registrador y abre el cliente.
`K:\eMule-Prueba\Temp` e `Incoming` quedan separados de `K:\emule\temp`.
La copia de ajustes está limitada a números de conexión/búfer; no incluye datos
de identidad, credenciales, créditos, amigos ni descargas anteriores.

## Guarda de memoria y progreso

El contador de payload retenido funciona aunque el registrador esté desactivado.
Al alcanzar 128 MiB aplaza lecturas de los pares que descargan; reanuda a 64 MiB.
Reutiliza `pendingOnReceive` y el refresco del limitador existente. No descarta
paquetes ni modifica su formato. Servidores, Kad y pares sin descarga activa
mantienen la recepción normal; el control de un par que descarga comparte su TCP.

Es un umbral de admisión, **no un techo exacto de working set**: una recepción ya
iniciada, framing, descompresión y caché del SO tienen sus propios recursos.
Los timeouts existentes permanecen: esperas locales muy largas pueden terminar
sesiones y exigir su reanudación normal. Ese comportamiento requiere prueba real.

Bajo presión, los archivos pequeños entregan/retiran datos accionables sin esperar
al temporizador largo. Las escrituras puramente pendientes no añaden consultas de
disco. Un archivo sano pausado retira sus buffers escritos mediante el mismo
`FlushBuffer`, conservando hashes y metadatos; los errores no se reintentan por esa
ruta. Así esos buffers no bloquean indefinidamente las demás recepciones.

## Evidencia y límites

Pruebas nativas focalizadas locales MSVC 14.44 `/W4 /WX /O2 /MT /Zi /DEBUG`: PASS.
Incluyen una escritura OVERLAPPED real, otro handle de datos normal, bloqueo
controlado del flush, capacidad, admisión con 80 archivos, intervalos nuevos,
error, excepción, vuelta del reloj, cierre, propietario destruido y renombrado.
La prueba reproduce el bloqueo de renombrado mientras hay un duplicado ordinario
abierto y confirma que desaparece tras drenarlo; el contenido recibido no cambia.
Los umbrales, histéresis y LastError de la guarda pasan sin activar el registrador.
El registrador vuelve a pasar enabled/disabled, cuatro productores, estado entre
traducciones y LastError después de conectar el contador de recepción.

[CI 48034932883](https://github.com/Cacheirez/eMule/actions/runs/48034932883): **PASS** sobre `1fc625798dd90a47077cbc478108301e9835f805`.
Compilación integral referencia/candidato x64 Release, test nativo v141 y TLS
33 comprobaciones, cero fallos. Tres arranques/cierres con código 0 y 36 respuestas
WM_NULL sin timeout en reposo. Candidato off/on conserva el perfil conflictivo,
modo HKCU, inicio automático y asociación simulados; rutas propias comprobadas.
Esto no mide rendimiento con descargas ni prueba el HDD real.
 Los PASS de
`ac1a688`/`473542d` son del diagnóstico anterior y no validan este cambio nuevo.
Siguen pendientes las descargas reales en HDD, extracción del anillo en un bloqueo,
sobrecoste de instrumentación, recuperación, integridad de `.part/.met` y regresión
de redes. MD4/AICH/ICH y formatos no se modifican, lo que no equivale a probarlos.

Quedan otras operaciones síncronas en GUI: consultas de longitud/espacio, ampliación,
hash y metadatos. La guarda de payload no sustituye la medición de memoria total
ni el ensayo real de pausa/reanudación TCP. Esta corrección no acredita por sí sola
el objetivo final de latencia o integridad: la primera prueba del HDD decidirá el
paso siguiente.
