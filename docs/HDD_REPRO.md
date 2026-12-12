# Cuarto candidato: guardado de .part.met y backups fuera de GUI

**Ensayo ya realizado por Miguel el 12-12-2026:** mejora parcial, persisten pausas.
Dump 9 analizado y símbolos confirmados: consulta GetLength en GUI. Informe
[HDD_DUMP9_METADATA_LENGTH.md](HDD_DUMP9_METADATA_LENGTH.md). No hace falta repetir
el mismo ensayo ni otro dump genérico para localizar esa ruta. Las instrucciones
siguientes documentan la entrega existente; todavía no hay un quinto candidato.

Paquete `eMule-Prueba-HDD-Metadatos-cb36760.zip`, fuente `cb36760`. Cliente completo portable, sin otra
cuenta Windows, INI manual, registro ni depurador. Conserva IOCP32, crecimiento
y sincronización periódica fuera de GUI; añade snapshots de metadata y backups.

1. Cierra cualquier eMule abierto.
2. Extrae la carpeta **eMule-Prueba-Metadatos** directamente en `K:\`.
3. Abre `K:\eMule-Prueba-Metadatos\INICIAR_PRUEBA.cmd`, conecta y añade descargas nuevas.

Usa una carpeta nueva y conserva las anteriores. Temp e Incoming quedan en ella;
no copies ni mezcles descargas/configuración del cliente habitual. El modo portable
también funciona al abrir el EXE directamente. El CMD activa el diagnóstico en
memoria, comprueba la unidad K: y evita otra instancia eMule ya abierta.

Con carga comparable, observa avance y respuesta; añade otra descarga mientras
las anteriores escriben. La nueva puede permanecer esperando hasta que termine
su primer guardado. Comprueba después el cierre normal. Si aparece error de
metadata, conserva su mensaje/etapa y evita reintentos repetidos. Reanudar permite
un reintento explícito. No fuerces disco lleno, desconexión USB ni cierre del proceso.

El cierre drena trabajos aceptados y puede tardar si el disco no responde. El
guardado INI de Preferencias/estadísticas conserva su ruta síncrona y la creación
del .part también; este paquete no acredita la eliminación de toda espera USB.
No cambies DPI, compatibilidad o ubicación del config durante esta primera prueba.

Si vuelve una espera prolongada, conserva un dump nuevo en el NVMe e indica
si coincidía con el síntoma. El PDB emparejado está junto al EXE; no reutilices
símbolos anteriores ni publiques dumps/capturas. El anillo incluye MetadataStage.
No hace falta capturar si el resultado ya es claro.

Para recuperar el uso habitual, cierra este cliente y abre el habitual. Conserva
la carpeta si quedan descargas de prueba. CI PASS no equivale a aceptación HDD.
