# Dump 10: candidato correcto, historia demasiado corta para explicar la pausa

## Resultado e identidad

Miguel comunica otra pausa de varios segundos y pérdida transitoria de escalado.
El candidato de tamaño **NO queda aceptado** con ese ensayo.

La imagen está en una extracción anidada del paquete de prueba:
`K:\eMule-Prueba-HDD-Tamano-3024ad1\eMule-Prueba-Tamano\emule.exe`.
Corresponde a fuente `3024ad1`, CI `48986401284`, GUID CodeView/PDB
`b471d5fd-34b6-4f93-8fd9-80c991b35fc6`, age 1. La extracción anidada es compatible
con los directorios portables junto al EXE; no se atribuye el síntoma a esa ruta.

Captura del **13-12-2026 22:35:22 Europe/Madrid**, 21:35:22Z; proceso activo
3 h 34 min 51 s. Dump de 263.640.508 bytes, SHA-256
`dc5ab31abb2a1c52703beffe177e6949a0aa589b8a4e0fb587fb4ee33bb9a149`.
Se preservan copia, identidad, símbolos y resúmenes en local. No se publican
dump, capturas, anillo, logs completos ni nombres de descargas.

## Qué muestra la captura y qué no

El hilo GUI `0x4678` está en una llamada de propiedades de ventana, dentro del
procesamiento idle de MFC y controles:

```text
win32u!NtUserGetProp / user32!GetPropW
comctl32 (subclass de controles)
CWnd::WindowProc / AfxCallWndProc
CWnd::SendMessageToDescendants
CWinThread::OnIdle / CWinApp::OnIdle
CemuleDlg::OnKickIdle
CWnd::RunModalLoop
```

No aparece en una espera de metadata, tamaño o finalización IOCP. Pero una sola
pila **no mide cuánto dura esa llamada**, ni demuestra un bug en MFC/comctl32,
un cambio de DPI o que la pausa ya haya finalizado. No confundir esta pila con
la espera normal GetMessage del dump 9.

`!analyze -hang` genera el bucket APPLICATION_HANG de NtUserGetProp a partir de
esa pila: no añade una medición de duración ni identifica por sí mismo la causa.
La consulta `!locks` no dispone de ExpSystemResourcesList en este dump de usuario;
su salida de cero recursos no sirve para excluir bloqueos kernel/USER.
Los argumentos locales optimizados no fiables tampoco se interpretan como
un mensaje DPI concreto. No se modifican DPI, manifest ni compatibilidad por esta captura.

La pérdida de escalado comunicada queda como síntoma observado por Miguel.
La sustitución temporal de una ventana que no responde sigue siendo una hipótesis,
no una demostración obtenida del dump de eMule ni una avería de pantalla confirmada.

## El anillo ya no conserva una historia suficiente

8.192 eventos, secuencias **1161258–1169449**, abarcan solamente **1,831851 s**.
No hay descartes por colisión; las vueltas anteriores sí se sobrescriben.
Se registran 657 notificaciones de finalización, con 25.107.502 bytes reportados,
durante esa breve ventana: el detalle de E/S consume rápidamente la capacidad.
No se convierte esa suma en prueba de hash/integridad de cada buffer.

Por tanto, el anillo **no permite reconstruir una pausa de varios segundos**
anterior a esa ventana. Que no aparezca en ella no niega el síntoma comunicado.
No hace falta suponer que el usuario abrió una versión anterior: su identidad está confirmada.

Mediciones retenidas, identificadas por hilo:

| Ámbito | Hilo | Duración máxima | Interpretación |
| --- | --- | ---: | --- |
| HashSinglePart / HashPart | GUI `0x4678` | 334,519 ms | Trabajo de hash de parte aún síncrono en GUI |
| FlushBuffer que lo contiene | GUI `0x4678` | 334,531 ms | Misma pausa anidada, no otra pausa adicional |
| HashRead anidado | GUI `0x4678` | 52,309 ms | No equivale al coste total del hash ni a tiempo físico aislado del HDD |
| Timer / QueueProcess | GUI `0x4678` | 15,773 / 15,769 ms | No cubren todo el trabajo GUI; no sustituyen una sonda de respuesta |
| ExtentValidation | worker `0x4dec` | 1.981,644 ms | Tamaño/crecimiento/validación fuera de GUI |
| WriteSubmit | worker `0xa20` | 752,361 ms | La llamada de envío de E/S también puede tardar, fuera de GUI |

Otro hash de parte GUI dura 15,748 ms. El intervalo máximo entre comienzos del
timer es 396,900 ms. El hash de 335 ms terminó 1,262 s antes del último evento.
**No basta para atribuirle la pausa de varios segundos o el cambio de escalado.**
Sigue siendo una deuda de respuesta real, identificada en
[HashSinglePart](https://github.com/Cacheirez/eMule/blob/3024ad1ea4b3211ae8838964674a385d0f3c1612/srchybrid/PartFile.cpp#L3327),
pero no justifica afirmar que trasladarlo resolverá el síntoma actual.

## Estado de las operaciones al capturar

- Cinco propietarios en la cola. Listas IOCP pendiente/local/entrante: **0/0/0**;
  los contadores admitidos también suman cero. Máximo histórico IOCP: 32.
- Payload retenido: **3.070.854 bytes (2,93 MiB)**; guarda de recepción abierta.
- Metadata reservada: cero bytes; sin solicitudes activas, pendientes, dirty
  ni failed en esos cinco propietarios. Worker esperando su evento.
- Sin solicitudes de tamaño pendientes, errores de tamaño, necesidad de trim ni
  estado de tamaño fallido en los cinco propietarios. Sus extensiones son conocidas.
  Los dos servicios AsyncFileSync están esperando; sync periódico outstanding cero.
- Puerto IOCP y campos de error asíncrono de los propietarios: cero. Esto no es
  una certificación histórica de ausencia de todo error ni de salud del dispositivo.

Las notificaciones de escritura retenidas tardan hasta 2.100,074 ms desde el
encolado inicial, incluidas las colas; no es una medición exclusiva del HDD.
La captura confirma trabajo/progreso y validación de tamaño en worker, pero
no una garantía global de latencia de interfaz ni la ausencia de otras rutas síncronas.

## Siguiente tarea recomendada: capturar el episodio, no adivinar otra corrección

Preparar una captura automática de pausas y una historia GUI independiente del
detalle masivo de E/S. Una nueva captura manual puede volver a perder el episodio
si la aplicación se recupera mientras se abre el Administrador de tareas.

Contrato recomendado para ese diagnóstico:

1. Identificar PID/HWND de la instancia de prueba concreta y medir respuesta con
   timeout; separar arranque, pausa y cierre, sin vigilar otras aplicaciones.
2. Conservar historia de tiempos/operaciones GUI o eventos lentos en un registro
   separado; no resolverlo únicamente aumentando sin límite el anillo de E/S.
3. Ante una pausa, capturar automáticamente una secuencia corta y acotada de
   stacks/dumps en el NVMe, con tope de archivos/espacio. Conservar PID, hora e
   identidad EXE/PDB; evitar capturas durante cierre voluntario y la repetición sin límite.
4. Probar primero el detector con un proceso sintético. No instalar una cuenta,
   modificar el perfil habitual, ejecutar carga en K: ni iniciar esa reproducción
   real automáticamente. Dumps y capturas siguen privados.

Después se decidirá si la siguiente corrección es el hash de partes, otra E/S
GUI o una ruta de ventanas. No desactivar MD4/AICH, no dar por explicado el DPI
ni abrir varias hipótesis de cambio de cliente con esta evidencia insuficiente.
Este bloque solo analiza/documenta: sin código del cliente nuevo, sin otro EXE
y sin repetir una CI que ya era válida para `3024ad1`.
