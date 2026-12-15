# Tamaño confirmado y validación fuera de la ruta GUI de descarga

## Alcance autorizado el 12-12-2026

Miguel autoriza retirar GetLength/validación del hilo GUI, conservar errores,
integridad y cierre, probar técnicamente y entregar otro cliente completo para K:.
El dump 9 de `cb36760` registra GetLength GUI de 3,258 y 4,148 s. No se repite
esa captura ni se usan descargas o configuración habituales para desarrollar.

## Contrato de tamaño y admisión

`FileExtent::Apply` consulta, amplía y valida el tamaño en un trabajador de prioridad
baja. Usa un handle propio reabierto, identidad contrastada con el duplicado
del handle ordinario y posición de archivo independiente. Un servicio FIFO admite
32 solicitudes, incluida la activa; cada propietario mantiene una. Saturación
aplaza la petición sin esperar en la descarga normal. Ningún CPartFile ni control
GUI entra en el trabajador. El handle duplicado se libera antes de Finished.

El propietario conserva una extensión confirmada mediante `FileExtent::State`:
crear el archivo vacío confirma cero; cargarlo confirma el resultado del trabajador.
Una solicitud de ampliación no confirma su éxito. Solo tras resultado correcto se
habilitan los rangos nuevos; el servicio también rechaza resultados incompatibles
con el mínimo y el límite inferior del plan. GetNeededSpace usa ese límite
confirmado, conservador en caso de desconocimiento/error, sin consultar el disco.
La longitud no se convierte en prueba de contenido válido: gaps, hashes y el
tratamiento de buffers pendientes conservan sus responsabilidades.

La descarga normal consulta/valida al requerir crecimiento y periódicamente
(31 s). Una consulta sin permiso de truncación puede coexistir con escrituras
en el prefijo confirmado. Si observa sobrelongitud, conserva esa observación y
frena nuevas admisiones hasta retirar todo el trabajo ya admitido de ese archivo.
Con contador admitido cero puede autorizarse una corrección de cola; desde que
se admite el plan exclusivo hasta consumir su resultado no entran escrituras
nuevas. No basta con que la lista kernel esté vacía: el contador incluye también
las colas de usuario. Se conserva el máximo IOCP32 y el presupuesto 128/64 MiB.

Una reducción por debajo de la extensión confirmada devuelve ERROR_FILE_INVALID;
no se rellena con ceros y se da por recuperada. Se detiene la admisión y requiere
recarga/rehash. Otros errores se publican por la ruta existente de excepciones de
archivo; Reanudar permite revalidar explícitamente sin olvidar el límite anterior.
No hay un bucle automático de reintentos tras el fallo.

La extensión previa a escribir se aplica también a archivos sparse/comprimidos;
los buffers solo se admiten dentro del tamaño confirmado. La preasignación completa
opcional se ejecuta en el trabajador y deja el tamaño exacto solicitado: ya no
necesita el antiguo byte centinela fuera del rango. El prefijo válido se conserva.

## Finalización, cancelación, carga y cierre

La finalización requiere un resultado nuevo con admisión quiescente en cada fase,
antes del hash final y antes del traslado. Se consume desde el propietario, sin
esperar en GUI. La copia/finalización cerca solicitudes nuevas de tamaño y metadata
antes del FlushBuffer de StopFile; no se renombra con handles de esos trabajos vivos.
Cancelar descarta futuras solicitudes y difiere el borrado hasta terminar las
aceptadas y retirar las escrituras. No se mata ningún trabajador.

El servicio de tamaño vive hasta después de destruir los propietarios. El cierre
drena sus solicitudes, valida tras el drenaje IOCP y guarda el snapshot final
de metadata antes de liberar rutas. No trunca durante otra operación de archivo.
Puede esperar al dispositivo; no se promete un timeout seguro ni se fuerza salida.

La carga inicial/importación mantiene una barrera explícita antes de confiar en
gaps/estado de hash: la consulta y corrección de tamaño se hacen en el trabajador,
pero esa carga espera su resultado. No se reescribe toda la inicialización de eMule.
El hash de partes usa la extensión confirmada para delimitar lecturas; el hash y
sus lecturas/comprobaciones de contenido permanecen intactos. AICH conserva sus
comprobaciones. Quedan otras operaciones de disco síncronas, incluido INI,
apertura/atributos de archivos, espacio libre y lecturas de hash que ya tenían
sus rutas; este cambio no afirma eliminar toda espera USB.

## Evidencia y límites de aceptación

PASS local MSVC 14.44 C++14 /W4 /WX: cinco suites nativas, incluyendo tamaño,
sync/payload, crecimiento, IOCP32 y metadata. La nueva usa el primitivo y estado
de producción, archivos reales e IOCP: productor libre con worker parado,
prefijo concurrente, posición intacta, identidad, confirmación, sobrelongitud sin
truncar, corrección exclusiva, conservación de bytes, reducción inesperada,
disk full inyectado, reintento, cola llena, sparse y drenaje/pinning al cerrar.
No es una prueba de fallo eléctrico ni de toda la integración MFC bajo errores.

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

Sparse en CI: PASS; archivos comprimidos, errores de toda la integración MFC,
transferencias reales y comportamiento HDD con carga siguen sin acreditarse por
esta matriz. No hubo que instalar herramientas adicionales para calcular el hash
del fixture: se usó CertUtil, con verificación posterior por el hash del cliente.

EXE/PDB y ZIP completo verificados. Miguel prueba en K: y comunica otra pausa de
segundos y pérdida de escalado el 13-12-2026: **NO ACEPTADO**. Dump 10 confirma
este ejecutable y tamaño en worker; la historia conservada de 1,832 s no localiza
la pausa completa. Se observa además hash de parte GUI de 335 ms, sin atribuirle
los segundos ni el DPI. Informe [HDD_DUMP10_SIZE_WINDOW.md](HDD_DUMP10_SIZE_WINDOW.md).
La siguiente recomendación es mejorar la captura, no repetir la misma prueba manual.
