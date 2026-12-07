# Compilación x64: procedimiento y bloqueo

Base: [`ac3d52e`](https://github.com/irwir/eMule/tree/ac3d52eafd88e9f6d9e0c2204c6dbead18db750b).
La [publicación oficial](https://github.com/irwir/eMule/releases/tag/eMule_v0.72a-community)
menciona Visual Studio 2026; el proyecto x64 versionado selecciona **v141_xp**
y MFC estático. No retargetear a v143 por comodidad: sería otra referencia.

## Requisitos verificados en los ficheros de proyecto

- C++/MSBuild, MASM, MFC del toolset seleccionado y toolset v141_xp.
- Windows SDK: includes explícitos `10.0.26100.0`; conservar también los requisitos
  XP del toolset. Su resolución conjunta aún no está probada.
- Seis proyectos relativos a la raíz, todos ausentes en el clon de la etiqueta:

| Biblioteca | Proyecto esperado por `srchybrid/emule.sln` |
|---|---|
| Crypto++ | `cryptopp/cryptlib.vcxproj` |
| id3lib | `id3lib/libprj/id3lib.vcxproj` |
| Mbed TLS | `mbedtls/visualc/VS2017/mbedTLS.vcxproj` |
| miniupnpc | `miniupnpc/msvc/miniupnpc.vcxproj` |
| ResizableLib | `ResizableLib/ResizableLib.vcxproj` |
| zlib | `zlib/contrib/vstudio/vc/zlib.vcxproj` |

El árbol `mbedtls` del tag contiene solo una parte de cabeceras; no acredita la
biblioteca completa. No hay `.gitmodules` ni lock de dependencias en esta base.
**Pendiente:** localizar las revisiones compatibles, comprobar licencias, rutas,
ABI/runtime y fijar cada SHA o archivo+SHA-256. No utilizar versiones actuales sin
verificar ni declarar reproducible una receta con versiones indeterminadas.

## Procedimiento preparado (pendiente de validación integral)

Con dependencias restauradas en esas rutas y componentes instalados:

```powershell
git switch modernization/async-download-io
.\tools\Build-Release.ps1 -VerifyOnly
.\tools\Build-Release.ps1
```

El script no descarga ni instala, ni cambia el toolset. Importa
`tools/ReleaseSymbols.props` mediante `ForceImportAfterCppProps` (punto de importación
verificado en MSBuild v170): añade `/Zi` y `/DEBUG` a Release sin quitar sus
optimizaciones. EXE y PDB esperados en `srchybrid/x64/Release`; todavía no generados.
Conservar los PDB exactos de cada EXE, configuración y SHA de fuentes/dependencias.
Para referencia limpia, compilar el tag en otro directorio con las mismas propiedades.

Entorno observado: VS 2022 Community, MSVC 14.44.35207, SDK 22621 y 26100.
Faltan MFC/v141_xp. El único intento de solución original termina con MSB3202
antes del compilador; no se presenta como fallo C++ del juego.

## Prueba independiente disponible

```powershell
cmd /c tools\diagnostics\test-recorder.cmd
```

Solo requiere MSVC x64/SDK, no MFC. La ruta de VS Community está explícita en el
script; adaptarla en otro entorno. Valida el registrador, **no compila eMule**.
No se ha añadido un workflow que prometiera compilar sin dependencias fijadas.
