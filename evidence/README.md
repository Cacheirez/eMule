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
