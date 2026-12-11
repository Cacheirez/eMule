# Segundo candidato: ampliación normal fuera de recepción

Paquete `eMule-Prueba-HDD-Resize-6b9f4df.zip`, fuente `6b9f4df`. Incluye la sincronización periódica anterior
y la nueva ampliación normal fuera de recepción/GUI. Cliente completo portable.

1. Cierra cualquier eMule abierto.
2. Extrae la carpeta **eMule-Prueba-Resize** directamente en `K:\`.
3. Abre `K:\eMule-Prueba-Resize\INICIAR_PRUEBA.cmd`, conecta y añade descargas nuevas.

No sobrescribas la carpeta de la prueba anterior ni muevas sus `.part/.met`.
La copia nueva usa `K:\eMule-Prueba-Resize\Temp` e Incoming propios. Conserva
`K:\eMule-Prueba` y `K:\emule` para recuperación. No requiere otra cuenta,
editar INI/registro ni instalar un depurador. No ejecutar dos clientes a la vez.
EXE portable incluso si se abre directamente; el CMD activa el diagnóstico.

Prueba una carga similar a la de las paradas breves y observa progreso, pausas,
respuesta de la ventana y finalización. No desconectes el HDD ni fuerces disco lleno.
La preasignación completa opcional conserva su ruta antigua; el perfil entregado
tiene AllocateFullFile=0, como el ensayo que produjo los dumps.

Si persisten las pausas, conserva un dump del proceso nuevo en el NVMe e indica
si coincidía con el síntoma. Sus símbolos nuevos están junto al EXE; no mezclar con
los PDB del candidato anterior. Mantener los dumps privados. No se exige otra
captura si el ensayo ya permite evaluar el resultado.

Para volver atrás, cierra este cliente y abre el habitual. Conserva la carpeta si
quedan descargas de prueba. CI PASS no equivale a resolución confirmada en tu WD.
