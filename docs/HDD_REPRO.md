# Prueba sencilla en el WD Elements K:

Esta guía corresponde al cliente completo **eMule-Prueba-HDD**, con la primera
corrección de sincronización y modo portable incorporado en el ejecutable.

## Tres pasos

1. Cerrar el eMule habitual para dejar libres sus puertos.
2. Abrir el ZIP y extraer su carpeta `eMule-Prueba` en `K:\`.
3. Abrir `K:\eMule-Prueba\INICIAR_PRUEBA.cmd` y conectar desde eMule normalmente.

No hace falta otra cuenta Windows, editar el registro, preparar un INI ni abrir
un depurador. Es el cliente completo, con los recursos e idiomas de la distribución
oficial y una configuración nueva. El CMD activa el diagnóstico en memoria y abre
`emule.exe`; comprueba que la carpeta esté en K: y que no haya otro eMule abierto.
El propio EXE mantiene el aislamiento aunque se abra directamente.

Temp e Incoming quedan **junto al ejecutable** en esa carpeta nueva. Por ejemplo,
`K:\eMule-Prueba\Temp`; la instalación `K:\emule` y sus temporales
`K:\emule\temp` permanecen separados. No mover ni copiar los `.part/.met` antiguos.
Si el extractor añade una carpeta intermedia, los temporales siguen junto al EXE
y en K:. Se conservan solo ajustes numéricos de conexión/búfer, con identidad nueva.
La copia de prueba no cambia el inicio automático, las asociaciones ed2k ni el
selector de directorios de la instalación habitual.

## Primera comprobación

Añadir descargas nuevas para la prueba y observar varios minutos con una carga
parecida a la que producía los bloqueos: primero una, luego varias simultáneas.
Indicar si la ventana sigue respondiendo, la velocidad aproximada y si los archivos
terminan correctamente. Una carga insuficiente o una prueba corta no demuestra
que el problema esté corregido. No desconectar el HDD ni forzar un disco lleno.

Para esta primera comprobación no se exige una captura manual. Si vuelve a
bloquearse, se preparará una captura concreta del proceso de esta copia; los
símbolos ya van junto al EXE y el registrador estará activado por el CMD.
Los dumps se mantienen privados y se guardan preferentemente en el NVMe.

Al terminar, cerrar esta copia y volver a abrir el eMule habitual. Conservar su
carpeta si hay descargas de prueba pendientes. No mezclar sus archivos con los
temporales antiguos. La aceptación del resultado depende de esta prueba real;
CI y pruebas nativas no sustituyen el HDD de Miguel.
