# Primera reproducción en el HDD de Miguel

## Objetivo y límite

Esta versión registra el trabajo de E/S; todavía no corrige la congelación.
La primera captura busca identificar la operación que bloquea la GUI. No hace
falta ejecutar toda la matriz de fallos ni desconectar el HDD en esta prueba.
Reservar NVMe para herramientas, símbolos y capturas; usar el HDD solo para
Temp/Incoming de prueba. No copiar `.part`, `.met` ni preferencias habituales.

## Preparación aislada

1. Utilizar una cuenta de Windows exclusiva de pruebas, por ejemplo `EmuleLab`.
   No arrancar el paquete desde la cuenta habitual para comprobar después las rutas.
   Una carpeta portable no basta: eMule puede seleccionar configuración de
   LocalAppData/ProgramData o la indicada por HKCU.
2. Desde esa cuenta nueva, extraer el paquete en una carpeta nueva del NVMe.
   Mantener juntos EXE y PDB del candidato. Preparar `config/preferences.ini`
   nuevo en **ASCII sin BOM**, con rutas ASCII en este ensayo (por ejemplo
   `C:\EmuleLab` y `H:\EmuleLab`). El lector CIni no interpreta UTF-16.
   Incluir `[eMule]`, `AppVersion=0.72a`, `Autoconnect=0`,
   `AutoStart=0`, `Port=55862`, `UDPPort=55872`, `OpenPortsOnStartUp=0` y
   `[UPnP]` / `EnableUPnP=0`. Añadir `TempDir=` e `IncomingDir=` con rutas
   absolutas nuevas del HDD. Conservar esos nombres para comprobarlos al abrir.
3. Solo en esa cuenta de pruebas, fijar `HKCU\Software\eMule`, DWORD
   `UsePublicUserDirectories=2`: hace que la selección use el directorio del
   ejecutable y evita heredar ProgramData. No cambiar ese valor en la cuenta habitual.
   Si no se puede garantizar el perfil o las rutas, detenerse antes de arrancar.
4. Antes de iniciar el candidato desde la misma consola, establecer
   `$env:EMULE_IO_DIAG='1'`. Comprobar en Preferencias las rutas activas del HDD,
   los puertos de prueba y UPnP desactivado antes de conectar o añadir descargas.

## Carga y captura inicial

Preparar archivos sintéticos en otra instancia/equipo de origen controlado:

```powershell
python tools/diagnostics/make_synthetic.py <carpeta-nueva-del-origen> --count 4 --mib 256
```

Los cuatro archivos y sus hashes deben conservarse en el origen. Compartirlos
desde ese origen por eMule y añadir sus enlaces al candidato. Primero una descarga,
luego cuatro simultáneas. Si la fuente no alcanza la carga que produce el problema,
registrarlo: no equivale a demostrar que está corregido. No usar descargas privadas
ni abrirlas desde esta configuración de prueba.

Registrar PID del candidato, hora, número de descargas, velocidad aproximada y
rutas reales. Ejecutar la sonda GUI con un CSV nuevo en el NVMe:

```powershell
./tools/diagnostics/Measure-UiLatency.ps1 -ProcessId <PID> -CsvPath <NVMe>\ui-hdd.csv -Samples 600
```

Si aparece el bloqueo, obtener inmediatamente un dump completo con ProcDump,
sin cerrar el candidato ni desconectar el disco:

```text
procdump64 -ma <PID> <NVMe>\hang-hdd.dmp
```

El dump contiene memoria y puede contener información privada. Mantenerlo local;
no subirlo a la PR ni incluirlo en un ZIP público. La captura provoca una pausa
propia: anotarla para no atribuirla al bloqueo original. No repetir capturas si
la primera es válida. El análisis con PDB y extracción del anillo se detalla en
[PERFORMANCE_DIAGNOSIS.md](PERFORMANCE_DIAGNOSIS.md).

## Qué devolver inicialmente

Informar si se reproduce, cuándo sucede, velocidad y número de descargas, y las
rutas locales del CSV/dump. Conservar el SHA del paquete/EXE empleado. No hace falta
enviar el dump completo al chat: primero se analizará localmente. Después se
decidirá si hace falta comparar NVMe u otra variante; no repetir toda la matriz
antes de examinar esta captura. Si no hay fuente sintética suficiente, comunicar
esa limitación antes de ampliar la prueba o usar datos habituales.
