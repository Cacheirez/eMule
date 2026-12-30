# Prueba Hashes: espera GUI al cerrar preferencias — 15-12-2026

## Resultado y límites

Miguel vuelve a observar pérdidas temporales de escala con el cliente `34f477c`.
La sesión real confirma cuatro episodios de sondeos sin respuesta. El ensayo
**NO acepta aún el HDD ni el escalado**. La verificación de partes sí aparece en
el trabajador, mientras las dos capturas señalan otra ruta síncrona de la GUI:
`CPreferencesDlg::OnDestroy → CPreferences::Save → fclose → CloseHandle → NtClose`.

Las dos capturas pertenecen al MISMO primer episodio. No hay pilas para los otros
tres: no se puede atribuir a Preferencias toda la congelación comunicada.
No se cambia el ejecutable ni se repiten builds/CI por este análisis documental.

## Identidad y sesión

Sesión del 15-12-2026, 11:43:47–12:27:15, hora de Madrid (43 min 28 s).
Cliente `34f477c`, SHA-256
`04f70b3999c245d5bb6c660800e1644b5c3a069b6e2409ea8756cdf7160ff4e4`;
GUID/age de AMBOS módulos del dump `44b3a83c-5130-4177-8b19-fd0cb3f13cb7`, 1,
coincidente con el PDB cualificado en CI 49402193027. Identidad: PASS.

Observador: 5.089 sondeos, 76 sin respuesta, sin timeouts de arranque;
dos intentos/dos dumps completos de 336.025.723 bytes, cero fallos de captura y
cierre solicitado normal. Copia privada con SHA-256 de los nueve archivos.
No se publican dumps, capturas, nombres de descargas, CSV ni logs completos.

## Historial de pausas

| Primer timeout (Madrid) | Primera respuesta posterior | Sondeos fallidos | Intervalo |
| --- | --- | ---: | ---: |
| 12:10:46,587 | 12:11:07,377 | 35 | 20,790 s |
| 12:12:51,354 | 12:13:11,752 | 34 | 20,399 s |
| 12:16:12,544 | 12:16:18,635 | 6 | 6,091 s |
| 12:23:15,748 | 12:23:16,381 | 1 | 0,640 s |

Son intervalos entre primer timeout y respuesta, no duraciones exactas del bloqueo
ni latencias de interacción. Las muestras comienzan después de detectar la espera.
El escritor de dumps puede perturbar el ensayo; las tres pausas posteriores no
coinciden con nuevas capturas. No comparar frecuencias con ensayos de otra carga.

Snapshots listos a las 12:10:46,602 y 12:10:57,252. El primer dump se termina a
12:10:56,737; el segundo, a 12:11:14,929. La GUI responde antes de terminar el
segundo escritor: el historial se mantiene independiente. El máximo de dos
intentos ya estaba consumido cuando aparecieron los otros tres episodios.

## Pila localizada y contraste de fuente

En ambas muestras, GUI 0x6284 en `NtClose`, desde `fclose`, al destruir el diálogo
de Preferencias. El PDB sitúa `CPreferences::Save+0x2be` en
`srchybrid/Preferences.cpp:1450`: cierre de `preferences.dat.tmp` después de
`fwrite`, antes de `MoveFileEx(...REPLACE_EXISTING | WRITE_THROUGH)`.
No es una espera de `HashSinglePart` ni evidencia de que deba modificarse MD4/AICH.
El dump de usuario no determina la causa interna de la espera en el sistema.

El anillo conservado cubre solo 6,483 s previos a su último evento (8.192 entradas;
secuencia 237.099 en ambas capturas, dropped=0). Registra scopes HashRead en el
trabajador 0x6bd8, ninguno en la GUI. Uno dura 6,544 s, incluyendo lectura/cálculo;
no dar esa duración como CPU ni como pausa GUI. En la captura ya no hay trabajo
de hash pendiente. Esto acredita la separación observada, no ausencia de toda E/S
síncrona restante ni una mejora global de rendimiento aceptada.

## Cola y protección de memoria

Mismos contadores en ambas muestras: 13 descargas, 11 solicitudes kernel pendientes
(STATUS_PENDING), 21 buffers en la lista local y 5.714 en la lista entrante;
5.746 buffers admitidos en total, suma consistente. **No son 5.746 escrituras
kernel simultáneas.** El pico IOCP conservado es 32. El escritor está en NtWriteFile.

Payload pendiente 84.409.433 bytes (~80,5 MiB), guarda de recepción pausada=1.
El contrato conserva umbrales de 128/64 MiB: una guarda activada no reabre al bajar
solo a 80,5 MiB. No se observa aquí cuándo se activó, porque el anillo es limitado.
Es compatible con detención de recepción por contrapresión además de la GUI
ocupada; no demuestra un fallo de red ni justifica quitar el límite de memoria.

Cero errores registrados de puerto, escrituras, hash, tamaño o metadata en los
campos inspeccionados; metadata y tamaño sin solicitudes activas o pendientes.
Las operaciones kernel pendientes aún no han devuelto un resultado: no se infiere
salud física del disco a partir de esos ceros.

## Escalado

En las respuestas válidas, DPI=96 y awareness=0; los ceros de los sondeos fallidos
son valores no disponibles, no cambios de DPI. Las dimensiones de ventana cambian
al principio del ensayo y luego quedan estables en las respuestas válidas.
El historial confirma las pausas, pero no identifica el mecanismo de representación
durante la falta de respuesta. No se propone ocultar el síntoma cambiando el DPI.

## Siguiente corrección recomendada

Preparar persistencia de preferencias fuera de GUI con snapshots inmutables:
recoger estado en el hilo propietario, conservar formato/identidad, orden de
guardados, temporal y reemplazo seguro, publicación de errores y drenaje al cerrar.
No ejecutar simplemente `thePrefs.Save()` en otro hilo: hoy lee estado global y
alcanza preferencias, estadísticas, directorios compartidos y creación de rutas.
Delimitar ese recorrido e instrumentar sus etapas antes de elegir la integración.

En el siguiente candidato, reservar la segunda captura para otro episodio después
de recuperar la respuesta, manteniendo las cuotas. Así se podrá distinguir esta
espera de las otras tres, sin pedir ahora repetir el mismo ejecutable ni dumps
manuales. Estas correcciones no están implementadas en `34f477c`.
