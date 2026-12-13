# Quinto candidato: consulta y validación del tamaño fuera de la ruta GUI

**Ensayo ya realizado por Miguel el 13-12-2026:** vuelve a comunicar pausa y pérdida
transitoria de escalado. Dump 10 identificado; la historia retenida de 1,832 s no
reconstruye los segundos completos. Informe [HDD_DUMP10_SIZE_WINDOW.md](HDD_DUMP10_SIZE_WINDOW.md).
La siguiente recomendación es preparar captura automática con historia GUI separada;
no pedir otro dump manual genérico. Las instrucciones siguientes conservan la entrega
existente; aún no hay nuevo cliente ni detector automático preparado en este bloque.

Paquete `eMule-Prueba-HDD-Tamano-3024ad1.zip`, fuente `3024ad1`. Cliente completo portable con extensión
confirmada por trabajador, corrección de sobrelongitud quiescente, metadata async,
IOCP32 y sincronización periódica fuera de GUI.

1. Cierra cualquier eMule abierto.
2. Extrae la carpeta **eMule-Prueba-Tamano** directamente en `K:\`.
3. Abre `K:\eMule-Prueba-Tamano\INICIAR_PRUEBA.cmd`, conecta y añade descargas nuevas.

Usa la carpeta nueva y conserva las anteriores. Temp e Incoming quedan en ella;
no mezcles datos/configuración del cliente habitual. El modo portable sigue activo
si abres directamente el EXE. El CMD activa el diagnóstico, comprueba K: y otra instancia.

Con carga comparable, observa avance, respuesta y finalización; añade también otra
descarga mientras las anteriores escriben. Una ampliación puede dejar datos esperando
su tamaño confirmado: no significa que se hayan descartado ni escrito correctamente
antes de tiempo. Si aparece error, conserva el mensaje. Reanudar permite reintentar
errores transitorios; una reducción inesperada exige recarga/rehash y no se rellena
automáticamente con ceros. No fuerces disco lleno, desconexión USB ni cierre del proceso.

Comprueba el cierre normal y deja que termine: drena trabajos aceptados y puede
tardar si el dispositivo no responde. La carga inicial/importación mantiene una
barrera de validación explícita. INI, espacio libre y otras operaciones conservan
rutas síncronas; no se promete eliminar toda espera USB con este cambio.

Si persiste una pausa prolongada, conserva un dump nuevo en el NVMe e indica
si coincidía con el síntoma. El PDB emparejado está junto al EXE; el anillo añade
ExtentValidation. No reutilices símbolos de los candidatos anteriores ni publiques
volcados/capturas. No hace falta capturar si el resultado ya es claro.

Para recuperar el uso habitual, cierra este cliente y abre el habitual. Conserva
la carpeta si quedan descargas de prueba. CI PASS no equivale a aceptación HDD.
