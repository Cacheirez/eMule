# Guardado de .part.met fuera de la interfaz

## Alcance autorizado y contrato

Miguel autoriza el 11-12-2026 implementar, probar técnicamente y entregar otro
cliente completo para K:. El dump 8 identifica la copia del backup inicial en
la GUI del candidato IO32. No se modifican las descargas ni el perfil habitual.
No se amplía este cambio a la persistencia INI ni a controladores/firmware USB.

El propietario serializa en memoria con el codificador original: versión, hashes,
tags, prioridades y gaps. Los datos no confirmados siguen constando como gaps;
retirar buffers escritos continúa siendo responsabilidad del propietario.
El worker recibe bytes propios e inmutables, rutas y un duplicado del handle,
sin CPartFile, listas MFC ni controles. Valida la identidad del archivo de datos,
obtiene su fecha y conserva la corrección horaria histórica antes de publicar.
Solo modifica los cuatro bytes de fecha del snapshot.

Un worker FIFO, a prioridad baja, admite hasta 32 solicitudes, incluida la activa.
El presupuesto global de snapshots es 64 MiB, incluidos los pendientes locales.
Cada propietario mantiene como máximo una activa y una pendiente; las peticiones
adicionales se condensan en una marca de nuevo guardado. La cola llena se reintenta
sin esperar en GUI. Un snapshot individual superior al presupuesto se rechaza
con error, nunca se trunca. La serialización y su memoria transitoria siguen en GUI.

## Recuperación, errores y vida de los archivos

1. Se escribe el snapshot en el staging histórico `.part.met.backup`, se aplica
   el commit configurado y se cierra antes de reemplazar el principal con
   `MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH`.
2. Los mismos bytes se escriben en `.part.met.bak.backup` y se reemplaza `.bak`
   únicamente tras escritura/commit/cierre correctos. Un fallo del backup no
   destruye el anterior ni oculta que el principal ya se publicó. Se conserva
   la opción de no sobrescribir un backup existente.
3. La política de commit permanece: siempre con CommitFiles >= 2; también durante
   cierre con CommitFiles >= 1. No se afirma durabilidad frente a pérdida eléctrica
   o errores del dispositivo fuera de estas garantías de Windows y configuración.

Los handles y payload se liberan antes de publicar Finished. El propietario
consume errores con etapa y código Win32, detiene la descarga y ofrece Reanudar
para un reintento explícito. No hay un bucle automático infinito tras un error.
Una descarga nueva permanece sin transferir hasta guardar principal y backup.
Completar/renombrar se difiere hasta consumir los resultados pendientes; cancelar
impide nuevas capturas y difiere el borrado hasta terminar las ya aceptadas.
Así no puede reaparecer un .met después de borrar o mover su .part.

El cierre drena los trabajos, realiza el snapshot final y espera su resultado;
no mata hilos ni libera propietarios con trabajos pendientes. Puede seguir
tardando si el dispositivo no responde. La conversión Shareaza que guarda y
recarga inmediatamente conserva una barrera explícita. Durante hashing no se
crea un snapshot nuevo: se drenan los capturados sin girar sobre una marca dirty.
El loader histórico permanece intacto y reconoce los formatos previos.

El conversor general drena su último guardado antes de publicar la descarga en
la cola, para no dejar ese guardado del conversor concurrente con el polling GUI.
Un error de metadata impide declarar la conversión correcta y conserva los
archivos convertidos para recuperación. El estado hashing puede omitir legítimamente
una captura nueva; se espera igualmente todo lo ya aceptado. No se afirma una
reescritura de toda la sincronización histórica del conversor ni una prueba
integral de importaciones: esta barrera se comprueba por inspección y build.

## Evidencia y límites

PASS local: cuatro suites nativas MSVC 14.44 C++14, /W4 /WX, Release; sync/payload,
crecimiento, IOCP32 y metadata. La última cubre productor libre con worker parado,
identidad/pinning, snapshots inmutables, orden, cola llena y reintento, presupuesto,
preservar backup, drenaje y fallos inyectados en las ocho etapas de escritura,
commit y reemplazo. Comprueba conservación del principal/backup anterior y
publicación de errores incluso si el principal ya cambió. Usa archivos sintéticos.

[CI 48822352710](https://github.com/Cacheirez/eMule/actions/runs/48822352710): **PASS**, fuente `cb36760675a3d9549788fffdfe09a1db2211e9b1`.
Cuatro suites nativas v141 (sync/payload, crecimiento, IOCP32 y metadata),
compilación referencia/candidato x64 Release y 33 comprobaciones TLS PASS.
Tres modos de arranque/cierre y 36 respuestas WM_NULL sin timeout en reposo;
el candidato crea una descarga sintética, guarda principal/backup idénticos,
cierra, vuelve a arrancar sin URI y el loader real restaura una descarga.
Segundo cierre correcto; .part de 0 bytes y formato 0xe0/hash esperados.
Perfil conflictivo, registro, asociaciones y autostart simulados preservados.
Firewall bloquea red; no hay transferencias ni prueba del HDD K:.

EXE/PDB y ZIP completo verificados. Miguel prueba en K: el 12-12-2026: mejora
parcial, menos bloqueos y más breves, todavía NO ACEPTADO. Dump 9 confirma el
trabajo de metadata fuera de GUI y dos pausas GetLength en GUI; análisis en
[HDD_DUMP9_METADATA_LENGTH.md](HDD_DUMP9_METADATA_LENGTH.md).
Los fallos inyectados ejercitan el helper
de producción, no toda la integración MFC ni una pérdida eléctrica real.
Siguen siendo síncronas otras rutas, incluidos INI, creación del .part y consultas
de espacio; no se promete eliminar todos los bloqueos USB con este único cambio.

## Intentos anteriores conservados

CI `48816994166`, fuente `3c48667`: build completo, cuatro suites v141, TLS y
smoke baseline/candidate-off PASS. El fixture de alta mediante URI de arranque
no creó la descarga: el código previo conserva m_strPendingLink pero llama al
handler con sendstruct vacío, que se descarta antes de llegar al guardado.
No se declara PASS de metadata ni se entrega ese run. El fixture corregido usa
el diálogo real Descarga directa y conserva inventario/log sintéticos al fallar;
no se modifica la ruta CLI ajena a este alcance. `48816055175` se canceló durante
preparación al quedar superado por la revisión de cierre/budget; no es un PASS.
