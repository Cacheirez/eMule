# Dump 9: mejora parcial y consultas de longitud en la interfaz

## Identidad y resultado

Miguel comunica menos bloqueos y de menor duración con eMule-Prueba-Metadatos,
pero el objetivo de ausencia de bloqueos sigue **NO ACEPTADO**.

El dump corresponde a `K:\eMule-Prueba-Metadatos\emule.exe`, fuente `cb36760`,
CI `48822352710`. CodeView GUID `00b32a55-58d4-4729-b689-5a565b46f45d`, age 1,
coincidente con el PDB verificado de la entrega. Captura: **12-12-2026 10:27:58
Europe/Madrid**, 09:27:58Z; proceso activo 7 min 18 s. Tamaño: 273.625.452 bytes;
SHA-256 `89f3c734cc6bfb4eb159fd75d6ed059001633fca52a6542505e581811778df35`.
No se publican el dump, capturas, anillo, nombres de descargas ni logs originales.

## La pila instantánea y la historia reciente dicen cosas distintas

Al capturar, el hilo GUI `0x425c` está en la espera normal de mensajes:

```text
win32u!NtUserGetMessage
user32!GetMessageW
AfxInternalPumpMessage
CWnd::RunModalLoop
CDialog::DoModal
CemuleApp::InitInstance
```

Esto **no demuestra ausencia de pausas anteriores**. El anillo conserva 8.192
eventos, secuencias 198119–206310, durante 24,756 s. No hay scopes abiertos entre
los comienzos retenidos ni eventos descartados por colisión; las vueltas anteriores
del anillo sí se han sobrescrito. No se convierte esta muestra en aceptación de UI.

En ese hilo aparecen 482 consultas instrumentadas `FileLength` terminadas. Dos
del mismo archivo tardan **3.257,823 y 4.147,683 ms**; las restantes de la ventana
no superan 0,105 ms. Terminan, respectivamente, 20,075 y 11,295 s antes del último
evento retenido. Son pausas ya finalizadas, no una espera continua de ambos tiempos.
El intervalo máximo entre comienzos del timer es 4.238,401 ms; su scope máximo
4.147,875 ms. Es una medida de continuidad del timer, no de toda interacción.

La instrumentación `FileLength` tiene una sola ubicación en esta fuente:
[CPartFile::FlushBuffer, líneas 4188–4192](https://github.com/Cacheirez/eMule/blob/cb36760675a3d9549788fffdfe09a1db2211e9b1/srchybrid/PartFile.cpp#L4188).
El scope contiene la llamada `m_hpartfile.GetLength()` cuando no hay ampliación
activa. No incluye serialización ni copia de `.part.met`. Los scopes anidados
FlushBuffer/PartProcess/QueueProcess registran la misma pausa de GUI.

Por tanto, el registro identifica tiempo de pared dentro de la consulta de
longitud en GUI. El dump de usuario posterior no muestra la pila kernel de esa
llamada ni permite determinar el bloqueo interno exacto del sistema de archivos.

## Metadatos, ampliación y escrituras

- Worker de metadata esperando su evento; snapshots reservados: **0 bytes**.
  En los diez CPartFile no hay metadata activa, pendiente, dirty ni failed.
  Tres transacciones alcanzan Done dentro de la ventana; de dos se conserva
  también el comienzo: **930,056 y 1.173,892 ms**, en el worker.
  Los dos scopes GUI SaveMetadata terminados duran como máximo **0,081 ms**.
  Hay evidencia de que ese trabajo quedó fuera de GUI en esta muestra; no una
  garantía de ausencia de cualquier fallo futuro de persistencia.
- Servicio sync/growth sin trabajo pendiente ni error registrado; no hay
  resize pendiente en ninguno de los diez archivos.
- **32** solicitudes enviadas pendientes, todas `STATUS_PENDING` (`0x103`),
  y máximo observado **32**. Todas pertenecen al archivo de las consultas lentas.
  Otros **32** elementos locales y **2.924** entrantes aún no enviados.
  La suma de los contadores de trabajo admitido de los propietarios coincide
  con esas tres listas: 2.988. No son 2.988 operaciones enviadas al kernel.
- Puerto IOCP sin error y sin error asíncrono pendiente en los diez propietarios.
  Payload retenido: **70.829.639 bytes (67,55 MiB)**; guarda de recepción pausada.
  Es compatible con la histéresis 128/64 MiB: permanece por encima de la cota baja.
- Dos notificaciones de finalización registran **99,874 y 99,873 s desde el
  encolado inicial**. Incluyen espera de cola y ejecución: **no** son una medida
  aislada del tiempo físico de escritura del HDD.
  En el worker, llamadas WriteSubmit sobre el mismo archivo de las consultas
  tardan hasta 4.244,387 ms. Hay progreso, pero con latencias elevadas.

## Correlación de almacenamiento, con límites temporales

Consulta System por XPath UTC exacto, ventana 09:22:58Z–09:32:58Z, IDs de
almacenamiento 7/11/51/129/153/157: un evento **disk 153**, record 112787, a las
**09:32:24,5547716Z**, para disco 9. Su mensaje registra un reintento de E/S.
Se produce **266,555 s después del dump**, no durante las consultas instrumentadas.
No atribuirle retrospectivamente esas dos pausas concretas.

La correlación de solo lectura observada a las 09:35:01,904Z es K: → disco 9,
USB, 999.501.594.624 bytes. Es una observación posterior, coherente con la anterior
correlación de esa unidad. No prueba por sí sola defecto físico del HDD ni
distingue dispositivo, enlace USB, alimentación, controlador o interacción de E/S.
No se hacen benchmarks, reparaciones, cambios de driver/timeout ni escrituras en K:.

La primera consulta restringida de eventos/CIM fue denegada: su resultado vacío
no se interpretó como ausencia de eventos. La lectura autorizada fuera de ese
entorno obtuvo el evento y la correlación; no se vuelven a pedir contadores de
fiabilidad que ya estaban indisponibles en el análisis anterior.

## Siguiente corrección acotada

La siguiente tarea recomendada es definir la consulta/validación del tamaño
fuera de GUI y luego implementarla. No basta con quitar esta llamada o suponer
un tamaño actualizado: conservar un límite de extensión confirmado, los errores
y el orden de las operaciones; una solicitud de ampliación no confirma su éxito.

El contrato debe abarcar la consulta inicial de FlushBuffer y su segunda
consulta de sobrelongitud, la eventual truncación segura y las consultas de
GetNeededSpace de la ruta habitual. Validar fuera de GUI los cambios reales,
coordinarse con escrituras, crecimiento, cancelación, finalización y cierre,
y evitar truncar mientras queden operaciones que puedan escribir después.
No convertir la longitud esperada en prueba de bytes válidos ni modificar gaps,
hashes, formatos o las comprobaciones de recuperación. Mantener el límite IOCP
y las cotas de memoria; no reducirlos por conjetura para esconder la espera.

El camino USB y sus reintentos merecen evaluación separada, sin convertir esa
investigación en requisito para quitar una consulta de disco del hilo GUI.
No hace falta otro dump genérico para localizar esta ruta. Este bloque analiza
y documenta: **sin cambios del cliente, sin nuevo ejecutable y sin repetir CI**.
