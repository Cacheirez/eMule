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
Hay muestras de ventanas de eMule en CI aislada; no hay capturas de descargas/HDD.
Consultar `docs/TEST_RESULTS.md`.

## Compilación completa comprobada

- Run `47963037917`, fuentes `ac1a688`: PASS de ambas variantes x64 Release/PDB.
- `artifact-verification-47963037917.json`: SHA-256, tamaños y GUID/age EXE/PDB.
- `ci-47963037917-binaries` y `ci-47963037917-logs`: artefactos descargados sin ejecutar.
- `emule-diagnostico-x64-ac1a688.zip`: paquete de diagnóstico con fuentes/licencias;
  CRC, cuatro hashes de binarios y once hashes de fuentes PASS.
- `reference-official/eMule0.72a_x64.zip`: referencia oficial independiente verificada.
- Ese paquete original solo acreditaba compilación; el smoke posterior usa
  exactamente sus mismos EXE/PDB. Relevo y hashes: `docs/BUILD_ARTIFACTS.md`.

## Smoke aislado y entrega para HDD

- `ci-47974082220-runtime`: PASS completo, tests `473542d`, aplicaciones `ac1a688`.
  TLS 33/33; tres arranques/cierres con código 0, 36 WM_NULL sin timeout en reposo;
  rutas config/Temp/Incoming propias, firewall activo y sin descargas.
- `ci-*-failure.log` y resultados de intentos anteriores conservan los errores del
  test y fixture, sin convertirlos en fallos del juego ni borrar evidencias.
- `emule-diagnostico-x64-hdd.zip`: 70567122 bytes, SHA-256
  `ebb2ce48b9424ab71617fad15a5258249f5979f797ba1d38882bd965b6fd2e96`.
  `delivery-hdd-verification.json`: CRC, cuatro binarios y 12 fuentes PASS.
- Siguiente tarea única: primera reproducción con el HDD de Miguel; procedimiento
  `docs/HDD_REPRO.md`. Ninguna prueba ha usado su perfil o sus descargas habituales.
