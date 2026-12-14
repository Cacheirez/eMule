# Verificacion de partes fuera de la GUI — PASS tecnico; HDD pendiente

## Autorizacion y alcance

Miguel autoriza el 14-12-2026 retirar lectura y verificacion de partes de la GUI,
conservar MD4/AICH, recuperacion, errores y cierre, realizar pruebas tecnicas y
preparar un cliente completo para K:. Las dos capturas reales de `3024ad1`
([diagnostico](HDD_AUTO_HASH_READ.md)) estan en ReadFile/CreateHash/HashSinglePart.
No se ejecuta eMule localmente ni se toca K: durante el desarrollo.

## Propiedad y concurrencia

`AsyncPartHash::Service` tiene un lector de prioridad baja y una FIFO de 32 trabajos,
incluido el activo. Cada CPartFile conserva como maximo una peticion. Solo el lector
activo reserva bytes (maximo 16 MiB; produccion solicita hasta PARTSIZE, 9.728.000).
Los trabajos en cola guardan rango, generacion, opciones y geometria AICH propia,
no buffers de partes ni punteros a CPartFile/GUI/hashsets mutables.

La admision duplica el handle para fijar identidad, sin consultar disco. En el
trabajador se abre un lector con posicion propia, se coteja identidad de archivo,
se consulta el tamano y se lee el rango en bloques de 8 KiB. Un error o lectura
corta no llega al calculo. Se comprueba de nuevo que el rango sigue existiendo.
Los errores y cancelacion son explicitos. El calculo usa el MD4 y el arbol AICH
de produccion sobre bytes propios. Se cierran lector y handle fijado antes de
publicar Finished con barrera atomica.

Cola llena aplaza sin esperar y conserva el trabajo pendiente. Cambios de gaps,
recepcion y retiro de escrituras alteran la generacion de la parte; tambien se
contrasta tamano/rango y ausencia de buffers solapados al aplicar. Un resultado
obsoleto no verifica datos nuevos. No se eliminan errores reales porque haya
cambiado la generacion.

## Aplicacion, disponibilidad y recuperacion

La GUI consume el resultado, compara MD4/AICH y mantiene las acciones originales
de corrupcion, gaps, estadisticas, ICH, peticiones AICH y publicacion. HashSinglePart
no vuelve a abrir/leer el disco. La recuperacion AICH tambien calcula su arbol en
el trabajador y compara los bloques en GUI; un resultado parcial solo recupera
bloques que coinciden con el arbol verificado.

La disponibilidad publica permanece cerrada mientras hay buffers o verificacion
pendiente, incluso mientras se esta aplicando un resultado. La recepcion de datos
usa gaps/datos para descartar duplicados, sin confundir la barrera de publicacion
con bytes faltantes. Sin hashsets necesarios se conservan flags de peticion y la
parte sigue sin publicarse.

Los snapshots .part.met incluyen como gaps las partes completas que aun no se han
verificado. No se introduce otro formato ni se marca exito por tener datos en disco.
El resultado aplicado vuelve a ensuciar metadata, para guardar los nuevos gaps
con la politica existente. Errores dejan la parte pendiente y se reintentan con
Reanudar. Las validaciones de tamano no corren simultaneamente con el hash propio.

Completar/trasladar espera a las verificaciones pendientes y vuelve a comprobar
gaps, buffers y escrituras. Un hash negativo revoca la intencion de completar;
no se reutiliza una solicitud anterior como prueba de datos correctos. Eliminar cancela y
aplaza hasta que el trabajo haya soltado sus handles, sin esperar normalmente en
GUI. El cierre drena IOCP y el trabajo de hash antes de cerrar/guardar el propietario;
solo esta barrera de cierre puede esperar a disco o a una plaza de la cola llena. El trabajador no modifica objetos
que se puedan destruir ni fuerza la terminacion de hilos.

## Pruebas y limites actuales

- Suites nativas anteriores: PASS local, conservadas.
- Worker nativo: lectura/rango/posicion, EOF/corta/error, identidad, cola 32,
  cancelacion, drenaje y bombeo GUI mientras una lectura esta bloqueada.
- Cliente aislado CI: vector MD4/SHA1 conocido, arbol AICH de dos bloques con raiz
  calculada independientemente, discrepancias MD4/AICH, generacion obsoleta,
  ausencia de hashset, ICH y recuperacion parcial AICH. El fixture de finalizacion
  de 64 KiB atraviesa ademas la verificacion de parte diferida antes del hash final.

**Build completo y ensayos MFC: PASS en CI 49402193027, fuente `34f477c`.**
ICH, AICH parcial y parte derecha completa, hashes conocidos, discrepancias,
generaciones, hashset ausente y barreras de disponibilidad/finalizacion: PASS.
Seis suites nativas, TLS, tres modos de arranque/cierre (36 sondeos WM_NULL),
metadata primaria/backup/recarga y fichero de 64 KiB integro en Incoming: PASS.
GUID/age EXE/PDB cotejados y SHA de los procesos probados coincidente.
[CI](https://github.com/Cacheirez/eMule/actions/runs/49402193027).
Los hooks sinteticos solo estan presentes en el build portable de prueba y exigen
entorno github-hosted ademas de variables explicitas. No se activan en la prueba
normal de Miguel. No equivalen a red real, fallo electrico ni toda la matriz de
filesystem/dispositivos. El HDD y las pausas posteriores siguen pendientes de
comparacion con el nuevo ejecutable; otras rutas sincronas permanecen documentadas.

### Incidencia del fixture ICH

CI 49391569936 y 49394367578 compilan y completan el recorrido integrado de
64 KiB, pero el autoensayo devuelve 19 antes de recuperar ICH. El propietario
sintetico sembraba el tamano sin retirar `m_forceExtentCheck`, que empieza true.
`FlushBuffer` retorna ante esa barrera; la marca deleting del fixture impide
admitir una validacion real. Se completa el estado sintetico igual que
`PollExtentResult` tras aceptar el tamano. No se altera ninguna barrera de
produccion ni la comprobacion de espacio libre. Confirmado posteriormente en CI.

CI 49399267281 confirma progreso: ICH recupera todos los gaps, saved=1 y
pending=0; se interrumpe despues, antes de retirar corrupted_list. El fixture
no inicializaba CorruptionBlackBox; VerifiedData indexa su array por parte.
Creacion/carga normales llaman Init(fileSize), pero estos dos propietarios
sinteticos se construyen sin pasar por esas rutas. Se inicializa tambien ese
registro en los fixtures ICH/AICH; no se omite VerifiedData ni su asercion final.
Ese ensayo no era PASS global. La revision `34f477c` posterior pasa toda la
validacion integral indicada arriba, sin omitir ninguna asercion.

### Temporizacion del autoensayo del observador

La primera ejecucion local del helper repinado `6567346` acaba los diez escenarios,
pero falla la asercion de historia durante writer timeout: el escritor vence a
1,504 s, y el siguiente no_response llega a 1,520 s (sondeo 1 s + cadencia 0,5 s).
No se rebaja la asercion: se aumenta solo el deadline sintetico a 3 s, inferior
al retraso artificial del escritor de 5 s. El deadline real sigue en 20 s.
Cliente `34f477c` intacto. Helper `435ebab`: diez escenarios locales MSVC
x64 /W4 /WX y CI 49405238994 PASS, conservando la asercion de historia durante
writer timeout. Primera ejecucion local fallida conservada, no marcada PASS.
[CI helper](https://github.com/Cacheirez/eMule/actions/runs/49405238994).
