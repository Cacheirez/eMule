# Captura automática de pausas y historial GUI independiente

## Alcance e instrucciones

El cliente sigue siendo el candidato `3024ad1` (Tamaño), con su EXE/PDB y pruebas
integrales ya cualificados. Esta entrega añade un observador externo; **no afirma
corregir los bloqueos ni el escalado**. No cambia persistencia, hashes, errores ni
el cierre de eMule. La reproducción real del HDD sigue pendiente de Miguel.

1. Cerrar cualquier eMule abierto y extraer **eMule-Prueba-Captura** en `K:\`.
2. Abrir **INICIAR_CAPTURA.cmd**, conectar y probar descargas nuevas como antes.
3. Al acabar, usar **Finalizar prueba y cerrar eMule** en la ventana del observador.
   Primero detiene la vigilancia, después solicita el cierre normal. Confirmar el
   cierre en eMule y esperar su drenaje habitual.

El botón **Ver capturas en C:** abre la sesión en
`%LOCALAPPDATA%\eMule-HangCapture`. No hace falta cuenta adicional, depurador,
administrador ni ejecutar comandos. La ventana muestra el número de capturas.
Cerrar únicamente el observador deja eMule funcionando sin vigilancia.
No se prueba automáticamente K: ni se importa la configuración/descargas habituales.
Temp e Incoming quedan junto al EXE dentro de la carpeta nueva de K:.

## Contrato del observador

- Comprueba el SHA-256 exacto de `emule.exe`; rechaza otra instancia y crea su propio
  proceso. Conserva su handle, PID y tiempo de creación. Selecciona solo la ventana
  principal de ese proceso. No se conecta a un cliente existente.
- Copia el observador a C: antes de vigilar. C: se ha identificado localmente como
  NVMe; en ejecución exige unidad fija C: y rechaza componentes reparse del destino.
  Historial, instantáneas y escrituras de diagnóstico permanecen allí.
- Sondeo WM_NULL cada 500 ms después de cada respuesta; timeout de 1 s. Un hilo
  controlador detecta también un sondeo atascado en una API de ventanas (1,2 s).
  Solo arma la captura después de tres respuestas correctas. El arranque sin
  ventana se limita a 180 s y no genera dumps; las esperas iniciales se registran.
- Historial CSV separado del anillo de E/S del cliente: UTC, QPC/frecuencia, PID,
  HWND, fase, latencia, resultado/error, DPI, contexto de escalado y tamaño de
  ventana cuando responde. Dos CSV rotativos de hasta 4 MiB cada uno. La captura
  se ejecuta en otro hilo/proceso: el muestreo continúa mientras se escribe.
- Hasta dos intentos por sesión; sesión máxima de ocho horas. Memoria privada del
  cliente hasta 1 GiB para admitir la instantánea; archivo de hasta 768 MiB y
  alternativa reducida de hasta 64 MiB. Cuota total de 4 GiB entre sesiones,
  reserva de 2 GiB libres en C:. No borra capturas antiguas para hacer sitio.
  Una sesión agotada conserva historial y resultados, sin un bucle de reintentos.
- El escritor recibe únicamente el handle heredado del proceso propio, comprueba
  de nuevo PID/creación y captura una instantánea PSS. MiniDumpWriteDump trabaja
  sobre esa instantánea, con callback de escritura que impone el límite antes de
  cada escritura; los archivos parciales fallidos se eliminan.
- Deadline del escritor: 20 s. Solo puede terminar su propio escritor cuando este
  ya ha confirmado que PSS terminó de capturar. Si PSS aún no ha terminado, deja
  ese único hijo acabar y deshabilita nuevas capturas. Nunca termina ni suspende
  manualmente el cliente. Detener la vigilancia tampoco fuerza el cierre de eMule.

Una instantánea no es gratuita: la captura PSS y su memoria pueden añadir coste.
Un timeout detecta falta de respuesta, no identifica por sí mismo la causa. Si el
usuario cierra directamente eMule, su drenaje podría aparecer como pausa: usar el
botón de finalizar para excluir ese intervalo. Un bloqueo anterior al armado no
produce un dump. Si se agota cuota/tiempo, empezar otra sesión solo tras revisar
la evidencia y el espacio disponible. Los dumps pueden contener información
privada; permanecen locales, sin subida automática ni incorporación a Git/CI.

## Construcción y validación reproducibles

Con Visual Studio C++ y Python ya disponibles:

```powershell
./tools/diagnostics/Test-HangCapture.ps1
```

Compila x64 con `/std:c++14 /W4 /WX /O2 /MT /Zi` y solo arranca fixtures propios,
sin red, eMule real ni K:. El verificador revisa identidad del dump y sus streams,
historial, recuperación, rotación y cotas. El flujo CI independiente publica solo
el helper/ PDB, log de compilación y resumen sintético: **ningún dump**.

Casos: respuesta continua; arranque lento; pausa real con captura; fallback ligero
tras exceder la cota; pausa persistente con exactamente dos capturas; cuota
insuficiente sin parciales; timeout del escritor con cliente aún vivo e historial
continuo; cierre solicitado sin captura espuria. Todos inundan un anillo sintético
de 8.192 posiciones para comprobar que la historia GUI es independiente.
La prueba unitaria fuerza rotaciones y una escritura que cruza el límite del dump.

La prueba sintética no reproduce el dispositivo USB, sus fallos ni la pérdida de
escalado de Miguel. No sustituye la reproducción en K:. Se reutiliza la validación
integral del cliente de [CI 48986401284](https://github.com/Cacheirez/eMule/actions/runs/48986401284),
porque el binario del cliente no cambia.

## Referencias de API

Microsoft recomienda un proceso externo para
[MiniDumpWriteDump](https://learn.microsoft.com/en-us/windows/win32/api/minidumpapiset/nf-minidumpapiset-minidumpwritedump).
El escritor usa el contrato de
[exportación de instantáneas PSS](https://learn.microsoft.com/en-us/previous-versions/windows/desktop/proc_snap/export-a-process-snapshot-to-a-file)
y los [callbacks de E/S](https://learn.microsoft.com/en-us/windows/win32/api/minidumpapiset/ne-minidumpapiset-minidump_callback_type)
para identificar la instantánea e imponer la cota de bytes. No se invoca DbgHelp
concurrentemente en el mismo proceso.
