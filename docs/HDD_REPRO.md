# Tercer candidato: máximo de 32 escrituras pendientes de finalización

Paquete `eMule-Prueba-HDD-IO32-6990c84.zip`, aplicación `6990c84`. Cliente completo portable, sin otra
cuenta Windows, INI manual, registro ni depurador. Conserva crecimiento y sync en
segundo plano y añade admisión IOCP acotada; el guardado INI sigue siendo síncrono.

1. Cierra cualquier eMule abierto.
2. Extrae la carpeta **eMule-Prueba-IO32** directamente en `K:\`.
3. Abre `K:\eMule-Prueba-IO32\INICIAR_PRUEBA.cmd`, conecta y añade descargas nuevas.

No sobrescribas carpetas anteriores ni copies `.part/.met` viejos. Temp e Incoming
quedan dentro de la carpeta nueva. El EXE mantiene aislamiento también si se abre
directamente; el CMD activa el diagnóstico y comprueba unidad/otra instancia.

Con carga comparable, observa avance, paradas, respuesta y finalización. Comprueba
también abrir y cerrar Preferencias, como en la captura anterior. No cambies DPI,
compatibilidad ni ubicación de configuración en este primer ensayo del límite.
Config sigue en K: para comparar el cambio; aún puede existir una espera INI.

El cierre drena trabajos aceptados. Puede esperar si el disco va lento; no se
promete un plazo seguro para un dispositivo que no responde. No desconectes el
HDD ni fuerces disco lleno para esta primera comprobación.

Si persiste una espera prolongada, conserva un dump nuevo en el NVMe e indica
si coincidía con el síntoma. El PDB nuevo va junto al EXE; no reutilices símbolos
anteriores ni publiques el dump/capturas. El diagnóstico permite inspeccionar
profundidad y máximo IOCP. No hace falta capturar si el resultado ya es claro.

Para recuperar el uso habitual, cierra este cliente y abre el habitual. Conserva
la carpeta si quedan descargas de prueba. CI PASS no equivale a aceptación HDD.
