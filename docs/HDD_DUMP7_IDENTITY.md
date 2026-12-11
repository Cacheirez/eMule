# Dump 7: identidad del cliente y espera — 11-12-2026

## Resultado

Miguel informa de bloqueos independientes de Preferencias y aporta `emule (7)`.
El dump permite localizar la espera, pero **pertenece al primer candidato**:

- Imagen `K:\eMule-Prueba\emule.exe`, fuente `1fc6257`.
- PDB GUID `e6a031bf-9fdb-4e92-9d93-8891d7f1f5c2`, age 1.
- Dump 174.099.063 bytes, SHA-256
  `8782f4e75307f55640f6bab727086ea57ba01a1bbcbac2d8f8905f874215cd4c`.
- El proceso consultado después seguía abierto desde esa misma ruta y coincidía
  con el PID del dump. Respondía al consultar; no se ha cerrado ni reiniciado.

Los símbolos IO32 fueron rechazados por incompatibilidad y no se forzó su carga.
Se leyó el identificador CodeView del módulo y se usó el PDB de `1fc6257` para
el análisis. El primer intento no produjo un anillo exportado; el análisis correcto
posterior sí lo exportó/decodificó. No confundir ese error de herramienta con un
defecto nuevo de eMule ni asignar nombres de funciones con símbolos incompatibles.

## Pila capturada con símbolos correctos

```text
NtSetInformationFile
SetEndOfFile
CFile::SetLength
CPartFile::FlushBuffer
CPartFile::WriteToBuffer
CUpDownClient::ProcessBlockPacket
CClientReqSocket::ProcessPacket / PacketReceived
```

La captura confirma otra vez una operación síncrona de tamaño en recepción, ajena
al guardado de Preferencias. Los locales disponibles muestran tamaño consultado y
objetivo iguales, `0x96659000`; esa ruta antigua también llamaba a SetLength en
igualdad. No se conoce la duración total de la llamada abierta. Payload 3.262.070
bytes, guarda abierta. Estos valores **no son del ejecutable IO32**.

La ampliación normal en segundo plano y el límite 32 se introdujeron después:
el dump 7 no contiene ninguno de esos dos cambios. No prueba su fallo ni su éxito.
El guardado INI explicaba los dumps 3–6; no se extrapola a este estado diferente.

## Instalación comprobada sin modificar archivos

Se leyeron los tres EXE en sus rutas de prueba y sus SHA-256 coinciden con los
artefactos verificados anteriormente:

| Carpeta | Fuente | EXE bytes | Identidad |
|---|---|---:|---|
| eMule-Prueba | 1fc6257 | 9.448.448 | Coincide con el dump 7 y el proceso observado |
| eMule-Prueba-Resize | 6b9f4df | 9.450.496 | Candidato de ampliación instalado |
| eMule-Prueba-IO32 | 6990c84 | 9.453.568 | IO32 instalado, hash 5cec419311fc651f40f717ab723e717934106ab60afe43968e7effded2ffdee5 |

El launcher de IO32 apunta a su propio `%~dp0emule.exe`, no a otra carpeta. No se
ha demostrado un defecto del launcher ni cuál fue la secuencia de apertura usada.
El título común de versión 0.72a no permite distinguir los tres clientes visualmente.

## Siguiente acción y límites

Cerrar el cliente antiguo y abrir manualmente
`K:\eMule-Prueba-IO32\INICIAR_PRUEBA.cmd`. No hace falta volver a descargarlo ni
sobrescribir/mover temporales o configuración. Realizar la prueba del HDD con ese
proceso y, si vuelve a bloquearse, obtener un dump de él. Sus símbolos deben tener
GUID `8dd46406-ec0a-4e6d-9878-00b8db1e60ea`, age 1.

No se cambia código, recompila ni repite CI por un dump del candidato anterior.
IO32 conserva su PASS técnico y queda pendiente del ensayo identificado. La
persistencia de otros bloqueos comunicados no se descarta; su causa necesita la
captura del proceso correspondiente, sin atribuirles la pila de un binario distinto.

## Recuperación privada

Copia, identidad, logs correctos y anillo en `evidence/hdd-io32-dump7/`:
`emule-7.DMP`, `identity.json`, `correct-symbols.log`, `ring.bin`, `events.csv` y
`events-summary.txt`. El nombre del directorio describe el análisis solicitado,
no acredita la versión del módulo. No se suben dumps, capturas ni logs privados.
Solo se hicieron lecturas de instalación/proceso; no se ejecutaron pruebas sobre
descargas ni se alteró el proceso vivo.
