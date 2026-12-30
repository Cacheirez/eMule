# eMule — instrucciones permanentes

Trabajar en español de España. Destino: `Cacheirez/eMule`, rama
`modernization/async-download-io`. PR #1 contra `v0.72a`, en borrador, sin fusionar. Usar siempre
repositorio explícito en `gh`; no modificar `master`. Sin subagentes sin permiso.

Base intacta: etiqueta `eMule_v0.72a-community`, commit
`ac3d52eafd88e9f6d9e0c2204c6dbead18db750b`. No confundir `master` con esta base.
Antes de editar: comprobar HEAD, `git status --short`, rama y PR. Conservar cambios
locales. Leer primero `docs/ROADMAP.md`; ampliar por fichero y fragmento.

Alcance autorizado inicial: fases 0 y 1 (preparación y diagnóstico). No iniciar
reestructuración profunda ni fases 2–3 sin evidencias. Una tarea activa cada vez;
cambios pequeños, completos y revisables. Registrar resultados y limitaciones.
El 08-12-2026 Miguel pide continuar hasta un ejecutable completo sencillo de probar,
sin otra cuenta Windows. Autoriza una primera corrección acotada de sincronización
periódica y modo portable de prueba. HDD habitual: K:\emule\temp; no modificarlo ni
arrancar pruebas sobre sus descargas. Preparar rutas nuevas separadas en K:.
La influencia del almacenamiento está observada; la operación dominante sigue
pendiente de confirmar en su HDD. No declarar resuelto el bloqueo sin esa prueba.

Mantener GPL, protocolos eD2k/Kad, GUI y formatos `.part`/`.part.met`. No eliminar
MD4/AICH/ICH ni debilitar persistencia. Respetar orden, propiedad de memoria,
cancelación y cierre. Evolucionar IOCP antes de plantear reemplazarlo.

No usar descargas, configuración, puertos ni directorios reales para pruebas.
Solo archivos sintéticos y directorios aislados. No publicar volcados, binarios,
datos privados ni credenciales. Miguel autoriza desde el 07-12-2026 preparar e instalar
el entorno. El 08-12-2026 amplía la autorización: continuar autónomamente con
pruebas técnicas aisladas y preparación hasta que necesite reproducir la versión
en su HDD. No usar su perfil habitual ni confundir un smoke de CI con esa reproducción.
No se elude UAC ni ningún control de plataforma; la PR permanece sin fusionar.
Acotar logs y salidas; conservar evidencia local y resúmenes pequeños.

Separar inspección estática, prueba del registrador, compilación integral y
reproducción HDD/NVMe. Compilar no demuestra que la congelación esté resuelta.
Marcar lo no ejecutado PENDIENTE y los fallos de entorno como BLOQUEADO.
No repetir pruebas sin cambios ni atribuir causalidad a una correlación.

Actualizar `docs/ROADMAP.md`, `docs/TEST_RESULTS.md` y el documento técnico afectado
tras cada bloque. Al detenerse: SHA, trabajo publicado/local, pruebas, bloqueo,
siguiente tarea y recuperación. No fusionar la PR sin autorización expresa.
