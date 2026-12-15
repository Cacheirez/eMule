# Captura automática real: lectura para verificar partes bloquea la GUI

## Resultado

Miguel confirma otro bloqueo con recuperación automática al probar el observador
actualizado. Esta vez la vigilancia es válida: **16 min 12,8 s**, de 17:11:40 a
17:27:53 del **14-12-2026, Europe/Madrid**, 1.810 sondeos, 115 fallidos, dos
instantáneas completas correctas y cierre solicitado normalmente. Sin errores del
escritor, pérdida de ventana ni sustitución del proceso observado.

**Los dos volcados sitúan la GUI dentro de `ReadFile`, leyendo para verificar
una parte descargada.** Uno llega desde el temporizador de descargas y el otro
**desde la recepción de un paquete**. Es una ruta concreta del bloqueo capturado;
no se extrapola a cada pausa posterior ni se declara eliminado todo bloqueo USB.

Cliente `3024ad1`, GUID/PDB `b471d5fd-34b6-4f93-8fd9-80c991b35fc6`, age 1,
emparejado en ambas capturas. No se modifica ni arranca el cliente durante este
análisis; no se escribe en K:. Origen, hashes, dumps y CSV permanecen privados.
El reporte no publica nombres de descargas ni volcados/capturas.

## Pilas y significado

GUI `0x3a74`, en las dos muestras:

```text
ntdll!NtReadFile
KERNELBASE!ReadFile
CFile::Read
CKnownFile::CreateHash
CPartFile::HashSinglePart
CPartFile::FlushBuffer
```

Primera ruta inferior:

```text
CPartFile::Process
CDownloadQueue::Process
CUploadQueue::UploadTimer
bucle de mensajes GUI
```

Segunda ruta inferior:

```text
CPartFile::WriteToBuffer
CUpDownClient::ProcessBlockPacket
CClientReqSocket::ProcessExtPacket / PacketReceived
CEMSocket::OnReceive
CAsyncSocketExHelperWindow::WindowProc
bucle de mensajes GUI
```

CDB recupera propietarios y números de parte distintos: no es una única parte
persistente en el mismo objeto. En ambos casos la muestra está dentro de la
lectura, no ejecutando instrucciones MD4/SHA. `CreateHash(CFile*, ...)` lee bloques
de hasta **8 KiB**, pero esos bloques siguen siendo síncronos: reducir el tamaño
del bucle o ceder entre lecturas no evita que una sola lectura detenga la GUI.

Esto proporciona un mecanismo para la observación previa de Miguel: cuando se
bloquea ese hilo, tampoco puede despachar normalmente las recepciones restantes,
el temporizador de descargas o la actualización de velocidades. **No se ha medido
tráfico externo de red**; el valor 0 de todas las descargas no prueba por sí mismo
un fallo de red ni un bloqueo del control por memoria.

## Tiempo y correlación con el historial

| Medida | Captura 1 | Captura 2 |
| --- | --- | --- |
| Preparación de captura (hora Madrid) | 17:12:02,199 | 17:12:13,060 |
| Ruta GUI | Temporizador | Recepción de datos |
| Lectura/hash ya en curso, cota inferior | 1,281 s | 2,901 s |
| Historia de E/S retenida | 1,466 s | 2,571 s |
| Payload contabilizado | 18,34 MiB | 30,36 MiB |

Las cotas inferiores se calculan con QPC de `diagScope.m_start` recuperado de la
pila y el último evento grabado antes del snapshot. La segunda apertura de scope
ya había salido del anillo: se recupera directamente de las variables de la pila.
**No son la duración total de cada hash ni de una llamada individual ReadFile**.
Pueden incluir lecturas anteriores y cálculo; la pila demuestra que al capturar
la operación actual es lectura bloqueada.

El CSV independiente conserva 15 intervalos de sondeos fallidos seguidos de
respuesta. El mayor tiene **15,708 s desde el primer timeout hasta la respuesta**;
no equivale a una medición exacta del inicio/fin de la congelación. Otras ráfagas
largas son de 15,222, 12,144 y 10,129 s con esa misma definición. El muestreo y
el timeout acotan su precisión. Ambas capturas se consumen al principio de la
sesión; las pausas posteriores solo tienen historial, no más pilas.

Los escritores terminan a las 17:12:11,762 y 17:12:21,267. También hay intervalos
largos de falta de respuesta mucho después, sin escritura de dumps activa.
La captura PSS tiene coste y no demuestra ser neutra en las primeras pausas;
pero no explica por sí sola las pausas registradas minutos después.

En las respuestas se conserva DPI 96 y contexto unaware; aparece un tamaño de
arranque y después un tamaño estable. No se consulta esa geometría durante los
sondeos fallidos. **No confirma ni descarta el escalado de la ventana sustitutiva
que Windows muestra al no responder**. No hay justificación para tocar DPI.

## Colas, memoria y errores en las instantáneas

| Estado en memoria | Captura 1 | Captura 2 |
| --- | ---: | ---: |
| Escrituras enviadas aún en lista IOCP | 28 | 20 |
| Preparadas localmente sin enviar | 4 | 13 |
| Admitidas en cola entrante sin enviar | 1.209 | 850 |
| Total admitido con propietario retenido | 1.241 | 883 |
| Pico de escrituras enviadas | 32 | 32 |
| Guarda de payload pausada | No | No |
| Snapshots de metadata en bytes | 0 | 0 |
| Error del puerto IOCP | 0 | 0 |

Se recorren las listas del dump y se contrasta que la suma de admisiones por los
siete propietarios coincide con las tres listas. En la primera, las 28 solicitudes
IOCP están pendientes; en la segunda, 15 ya tienen estado de éxito y cinco están
pendientes, aunque todavía figuran en la lista. No se interpreta éxito del estado
kernel como buffers ya publicados por la GUI.

El trabajador de escritura está dentro de `NtWriteFile -> WriteOneBuffer` en ambas
muestras. La lectura de GUI coincide con actividad/espera de escritura del HDD.
La presión de almacenamiento es compatible con los síntomas, pero estas capturas
de usuario no identifican un defecto del dispositivo, controlador, firmware ni
cuantifican su velocidad física. No se amplía concurrencia ni se cambian timeouts.

El límite 32 sigue respetado. La guarda 128/64 MiB está abierta en ambas muestras;
no es la condición que está parando la GUI en estas capturas. En los siete
propietarios no hay error asíncrono de escritura, error de extensión ni metadata
fallida. Tampoco hay metadata o validación de tamaño pendiente en esos instantes.
Esto no demuestra persistencia frente a fallo eléctrico ni ausencia global de
corrupción: solo describe el estado y la pila observados.

## Siguiente cambio recomendado: verificación de partes fuera de GUI

**PROPUESTO, pendiente de contrato/implementación específicos.** No se modifica
el cliente en este bloque de análisis ni se entregan binarios nuevos. El primer
objetivo es retirar lectura, seek/apertura y cálculo de la ruta habitual
`FlushBuffer -> HashSinglePart`, tanto desde recepción como desde temporizador.
No se desactivan ni reducen MD4, AICH, ICH ni los checks de partes.

Condiciones mínimas del cambio:

1. Separar petición/cálculo/aplicación del resultado: el trabajador no recibe un
   CPartFile mutable ni cambia GUI, gaps, listas compartidas o estadísticas.
   Lectura con posición propia; no compartir implícitamente el puntero de archivo
   mediante DuplicateHandle. Contrastar identidad y errores de apertura/lectura.
2. Cola y paralelismo acotados, sin espera al saturarse: conservar las partes
   pendientes/changed hasta admitir y consumir el resultado. No multiplicar las
   lecturas aleatorias concurrentes sobre el HDD para esconder el bloqueo.
3. Solicitar solo rangos elegibles y volver a validar generación/rango/identidad
   al aplicar: un resultado obsoleto no verifica datos nuevos, no rellena gaps y
   no permite compartir prematuramente. Preservar el acuerdo MD4/AICH, ausencia
   de hashset y recuperación ICH/AICH y sus contadores.
4. Fallos y lecturas cortas explícitos; nunca convertirlos en éxito ni perder una
   parte pendiente. Cancelación, eliminación, finalización/traslado y cierre deben
   invalidar o drenar peticiones antes de liberar propietarios/handles. No basta
   con ejecutar el HashSinglePart actual en otro hilo: hoy toca estado y logs.
5. Pruebas focalizadas de lectura bloqueada con GUI receptiva, resultados válidos,
   corrupción, AICH/ICH, hashset ausente, lectura corta/error, cola llena, cambios
   durante el trabajo, cancelación y cierre. Integración real del cliente aislado
   y nuevo ejecutable solo después de validar esas garantías; el HDD sigue siendo
   aceptación de Miguel.

Reutilizar resultados válidos de las otras rutas sin repetir builds completos por
este informe. La lectura final de archivo y otras rutas se auditarán solo donde
la nueva dependencia de resultados lo requiera; no abrir una reestructuración
completa ni retirar los límites de persistencia ya cualificados.

## Evidencia y recuperación

Local privado: `evidence/hdd-auto-capture-20261214/`, con dos dumps y sus SHA-256,
CSV, resultado del observador, identidad de módulo, logs CDB, anillos y resúmenes.
`inspect_queues.py` reproduce listas/contadores sin nombres de ficheros.
`hash-timing-summary.json`, `gui-summary.json` y `capture-*/queues-summary.json`
conservan las medidas. No publicar los originales ni logs completos.

Validación del análisis: símbolos/identidad, scopes QPC, dos pilas coincidentes,
listas/contadores consistentes y fin solicitado del observador **PASS**.
El resultado del observador no acredita por sí solo el drenaje ni exit code del cliente.
Cliente real HDD **NO ACEPTADO**; causa de estas dos capturas localizada en lectura
síncrona de verificación GUI. Pausas posteriores y escalado **sin atribución completa**.
