# Evidencia local reproducible

- `baseline-build.log`: único intento `MSBuild srchybrid/emule.sln /m /t:Build
  /p:Configuration=Release /p:Platform=x64 /nologo /v:minimal`; exit 1/MSB3202.
- `tools/Build-Release.ps1 -VerifyOnly`: exit 2, detecta seis proyectos externos,
  MFC y v141_xp ausentes. SDK 26100 presente.
- `cmd /c tools/diagnostics/test-recorder.cmd`: PASS disabled y enabled; x64 MSVC
  14.44.35207, 4 productores, 80000 muestras, wrap y colisión forzada. Anillo 720896 B.
- `python tools/diagnostics/decode.py evidence/recorder-test.bin --frequency 10000000
  --csv evidence/recorder-test.csv`: 8192 muestras válidas, sin fallo.
- Decodificador: prueba sintética de ordenación, exclusión de ranura ocupada y
  rechazo de longitud/tipo inválidos superada.
- Generador: dos archivos de 1 MiB con SHA-256 verificado aparte y rechazo de
  directorio existente. Sonda GUI/build: sintaxis PowerShell válida; props XML válido.

Logs, EXE, PDB, dump, binario del anillo y CSV son locales, ignorados por Git.
No hay capturas reales de eMule. Consultar `docs/TEST_RESULTS.md`.

## Compilación completa comprobada

- Run `47963037917`, fuentes `ac1a688`: PASS de ambas variantes x64 Release/PDB.
- `artifact-verification-47963037917.json`: SHA-256, tamaños y GUID/age EXE/PDB.
- `ci-47963037917-binaries` y `ci-47963037917-logs`: artefactos descargados sin ejecutar.
- `emule-diagnostico-x64-ac1a688.zip`: paquete de diagnóstico con fuentes/licencias;
  CRC, cuatro hashes de binarios y once hashes de fuentes PASS.
- `reference-official/eMule0.72a_x64.zip`: referencia oficial independiente verificada.
- Relevo compacto y hashes: `docs/BUILD_ARTIFACTS.md`. Primera prueba real pendiente
  de autorización; no se ha arrancado ninguna versión de eMule.
