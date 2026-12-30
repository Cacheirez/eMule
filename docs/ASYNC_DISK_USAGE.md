# Espacio ocupado fuera de GUI y actualización habitual

El dump de Preferencias cualificado localizó GUI en NtClose dentro de
GetCompressedFileSizeW, desde GetInfoSummary/OnLvnGetInfoTip. No establece duración
ni cambio real de DPI. Miguel autoriza corrección, revisión de usos, pruebas y
versión completa sin observador conservando perfil y descargas.

AsyncDiskUsage recibe solo ruta propia: un trabajador de prioridad baja, máximo
32 solicitudes incluido activo. GetCompressedFileSize conserva tamaño físico
para archivos comprimidos/sparse. Publica resultado solo tras volver la API,
incluidos sus cierres. Ningún CPartFile, CIni ni handle queda en la solicitud.
Error es desconocido, no cero; no se sustituye por tamaño lógico. Caché hasta 30 s,
un pendiente por propietario, renombrado cancela/invalida, errores reintentados
como máximo cada 30 s. Fallos nuevos se notifican sin detener la descarga por una
consulta informativa. Destrucción cancela sin esperar disco; parada global omite
pendientes y espera el activo antes de liberar el servicio. No fuerza terminación.

Tooltip, Propiedades y categorías consultan solo memoria; ? indica que todavía
no hay tamaño disponible, incluso en sumas parciales. Última recepción usa fecha
y progreso conocidos. La planificación no consume esta caché: normal usa la
extensión confirmada del validador; desconocida/fallida se carga en su totalidad.
Comprimidos/sparse reservan faltante más datos aún en buffer, acotado al total.
No se cambian MD4/AICH/ICH, formatos, límite IOCP ni admisión 128/64 MiB.
El único GetDiskFileSize restante está en la conversión, ejecutada por su propio
trabajador; se conserva su comprobación explícita de espacio y errores.

Prueba nativa nueva: PASS local MSVC /W4 /WX. Cierre bloqueado, 10.000 consultas
no bloqueantes, renombrado/cancelación, errores/reintento acotado, cola32, Stop
esperando activo, tamaño físico sparse distinto del lógico y cálculo conservador.
[CI52863794977](https://github.com/Cacheirez/eMule/actions/runs/52863794977): PASS integral y cuatro perfiles normales. No reutilizar un PASS del portable
como prueba de selección de perfil normal.

La variante normal omite EMULE_PORTABLE_TEST_BUILD y usa objetos/PDB separados.
Respeta selección original de perfil (usuario, público o junto al ejecutable).
Un marcador explícito emule.portable permite conservar el perfil local actual
sin cambiar HKCU y sin hooks de pruebas. Se consulta una sola vez al inicio.
La entrega de Miguel debe actualizar la carpeta actual, donde siguen sus diez
descargas; no sustituirla silenciosamente por el perfil antiguo sin parciales.
El paquete no contiene INI/DAT/MET del usuario ni configuración de pruebas,
observador o lanzadores de diagnóstico ejecutables. Actualizar con eMule cerrado, respaldo de
archivos sustituidos y conservación de config/Temp/Incoming, identidad, créditos
y rutas. No combinar los temporales de prueba con los habituales automáticamente.
La validación técnica no acepta la ausencia de otras pausas en el HDD.

## Validación final y entrega

Cliente186a11a: CI52863794977 PASS; ocho suites nativas, TLS33, integridad y
persistencia. Normal: cuatro modalidades, identidad y configuración previas,
recarga de una descarga, 48 respuestas GUI y cierre PASS. Actualizador3aadad6:
CI52864344305 PASS, incluso destino predeterminado, retirada al respaldo de
observador/launchers, datos intactos y reversión. Artefactos exactos/GPL/CRC PASS.
[Paquete e identidades](BUILD_ARTIFACTS.md). Uso real HDD/escalado PENDIENTE.
No se ha aplicado el actualizador ni arrancado eMule sobre datos reales.
