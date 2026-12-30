# Prueba vigente — eMule Preferencias

## Uso habitual: actualización que conserva el perfil actual

Paquete **eMule-Completo-Uso-Habitual-186a11a.zip**, raíz eMule-Uso-Habitual.

1. Cerrar todos los eMule y el observador. Extraer el ZIP en una carpeta nueva.
2. Abrir **ACTUALIZAR_EMULE.cmd**. INSTALACION.txt contiene la carpeta actual a
   actualizar; no se sustituye por la instalación antigua. Si falta permiso,
   usar Ejecutar como administrador, sin cambiar políticas.
3. Al indicar éxito, abrir **emule.exe en esa misma carpeta actual**. No usar
   INICIAR_CAPTURA. Los lanzadores y el observador anteriores quedan en el respaldo.

No se copia configuración de pruebas a otro perfil: se conserva el perfil actual,
su identidad, créditos, rutas, límites y descargas. No se mezclan Temp/Incoming.
Marcador emule.portable selecciona ese perfil sin cambiar HKCU y sin hooks de
pruebas. El actualizador comprueba procesos cerrados, hashes y respaldo; no inicia
el cliente ni borra capturas anteriores. Cerrar normalmente para drenar escrituras.
[Identidades y límites](BUILD_ARTIFACTS.md). Técnica PASS; uso real PENDIENTE.

## Historial — anteriores pruebas con observador

## Nueva entrega para probar en K:

Cliente a4e1fae y observador404c300 cualificados técnicamente; HDD pendiente.
Paquete completo **eMule-Prueba-HDD-Preferencias-a4e1fae.zip**.

1. Cerrar cualquier eMule y observador anterior. Extraer la carpeta nueva
   **eMule-Prueba-Preferencias** en `K:\`. Conservar carpetas/descargas anteriores.
2. Abrir **INICIAR_CAPTURA.cmd**, conectar y añadir descargas nuevas con carga
   parecida a las pruebas anteriores. No importar el perfil ni Temp habituales.
3. Al acabar, pulsar **Finalizar prueba y cerrar eMule**, confirmar en eMule y esperar
   al cierre normal. **Ver capturas en C:** abre la sesión del NVMe que debes comunicar.

No hacen falta cuentas ni volcados manuales. Máximo dos intentos por sesión,
uno por pausa; tres respuestas GUI consecutivas habilitan la siguiente captura.
No se envía ningún archivo automáticamente. No forzar el cierre durante el drenaje.
[Pruebas, identidad y límites](ASYNC_PREFERENCES_CANDIDATE.md).

## Historial — entrega Hashes anterior

## Resultado del ensayo 15-12 — no repetir ahora

Miguel ha completado Hashes: cuatro episodios sin respuesta, con recuperación.
Los dos volcados del primer episodio muestran cierre de preferences.dat.tmp desde
la GUI. Las otras tres pausas no tienen pila; cuotas de captura ya consumidas.
[Informe](HDD_HASHES_PREFS_CLOSE.md). No hace falta otro dump manual ni repetir este
mismo candidato ahora. Pendiente corrección de persistencia y mejor reparto de capturas.
Las instrucciones siguientes se conservan para recuperación de la entrega probada.

Cliente `34f477c` y observador `435ebab`, con pruebas técnicas PASS.
Paquete completo **eMule-Prueba-HDD-Hashes-34f477c.zip**. Mantener las carpetas
anteriores para sus descargas; usar una carpeta nueva para este ensayo.

1. Cerrar cualquier eMule y el observador anterior. Extraer **eMule-Prueba-Hashes**
   del ZIP directamente en `K:\`.
2. Abrir **INICIAR_CAPTURA.cmd**, conectar normalmente y añadir descargas nuevas
   con carga parecida a la que producía las pausas. No importar Temp ni perfil habitual.
3. Al acabar, pulsar **Finalizar prueba y cerrar eMule** en el observador, confirmar
   el cierre y esperar. **Ver capturas en C:** abre la carpeta de la sesión.

Temporales en `K:\eMule-Prueba-Hashes\Temp`; capturas/historial en
`%LOCALAPPDATA%\eMule-HangCapture` en C: (NVMe). No hace falta otra cuenta ni
volcado manual. Comunicar la sesión y si hubo pausa, pérdida de escala, recuperación
y bajada global a cero. Nada se envía automáticamente.

MD4/AICH, ICH y cierre seguro conservados. **La desaparición de los bloqueos en el
HDD sigue pendiente de esta prueba.** [Artefactos y hashes](BUILD_ARTIFACTS.md).

## Histórico: pruebas anteriores

# Resultado del último ensayo real — 14-12-2026

El observador corregido ha funcionado: sesión de 17:11 a 17:27 Madrid, dos volcados
correctos, historial continuo y cierre normal. El cliente vuelve a bloquearse y
recuperarse, como comunica Miguel. En las dos muestras la GUI espera una lectura
para verificar una parte; una de ellas está en la ruta de recepción.
[Análisis y siguiente cambio recomendado](HDD_AUTO_HASH_READ.md).

**No hace falta repetir ahora la misma prueba ni crear otro dump manual.** El
próximo ensayo recomendado será con una corrección de esa verificación, después
de pruebas técnicas y nuevo ejecutable. El cliente sigue NO ACEPTADO en HDD.

## Instrucciones de la entrega probada (conservadas)

# Prueba actual: actualizar la vigilancia conservando las descargas

La sesión anterior solo duró 2,658 s y no recogió volcados. El observador se ha
corregido y validado; el cliente sigue siendo Tamaño `3024ad1`.

1. Cerrar eMule y la ventana del observador.
2. Extraer **eMule-Actualizar-Vigilancia-02770d8.zip** en `K:\`, aceptando sustituir
   herramientas/lanzadores dentro de `K:\eMule-Prueba-Captura`. La actualización
   excluye cliente, configuración, Temp e Incoming; conserva las descargas de prueba.
3. Abrir **INICIAR_CAPTURA.cmd** en esa carpeta y repetir con la misma carga.
4. Al acabar, usar **Finalizar prueba y cerrar eMule**, confirmar y esperar; **Ver
   capturas en C:** abre la carpeta de la nueva sesión que debe comunicarse.

El observador debe permanecer abierto durante el ensayo. Si muestra Vigilancia
terminada antes de finalizar la prueba, conservar la sesión y comunicarlo.
El reporte de dos pausas con recuperación y velocidad 0 tras saturarse la bajada
queda registrado; hace falta correlacionarlo con una captura de esos momentos.
[Informe y límites](CAPTURE_WINDOW_RECOVERY.md). No usar ni modificar la carpeta
habitual K:\emule. Alternativa independiente: paquete completo
`eMule-Prueba-HDD-Vigilancia-02770d8.zip`, con los mismos EXE/PDB del cliente.

## Instrucciones históricas (v2, sustituida la vigilancia)

# Prueba actual: captura automática en K:, diagnósticos en NVMe

Usar **eMule-Prueba-HDD-Captura-v2.zip**. No requiere otra cuenta ni instalación.

1. Cerrar cualquier eMule y extraer **eMule-Prueba-Captura** en `K:\`.
2. Abrir **INICIAR_CAPTURA.cmd**, dejar abierta la vigilancia, conectar y probar
   descargas nuevas con una carga comparable a la que provoca la pausa.
3. Al acabar, usar **Finalizar prueba y cerrar eMule**, confirmar y esperar el cierre
   normal. **Ver capturas en C:** abre la carpeta de la sesión; comunicar esa ruta
   y si hubo pérdida de escalado, cuánto duró y si se recuperó.

Datos privados locales: `%LOCALAPPDATA%\eMule-HangCapture`. Hasta dos intentos,
CSV GUI separado y cotas de disco; [contrato y límites](STALL_CAPTURE.md).
Los dumps se quedan en C:, identificado como NVMe; Temp/Incoming de prueba siguen
junto al EXE en K:. No usar las carpetas ni descargas habituales.
Este paquete mantiene el cliente Tamaño `3024ad1`; sirve para obtener evidencia,
no declara corregida la congelación o el escalado. El ensayo real sigue PENDIENTE.

## Instrucciones históricas del candidato Tamaño sin observador

# Quinto candidato: consulta y validación del tamaño fuera de la ruta GUI

**Ensayo ya realizado por Miguel el 13-12-2026:** vuelve a comunicar pausa y pérdida
transitoria de escalado. Dump 10 identificado; la historia retenida de 1,832 s no
reconstruye los segundos completos. Informe [HDD_DUMP10_SIZE_WINDOW.md](HDD_DUMP10_SIZE_WINDOW.md).
La captura automática se ha preparado posteriormente, según las instrucciones actuales
del comienzo. Las instrucciones siguientes conservan la entrega anterior.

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
