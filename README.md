# La Pauta C2

Compresor óptico estilo CLA-2A (VST3, Windows) con interfaz dorada/negra de La Pauta.

## Controles
- **GAIN**: ganancia de salida (makeup). 50 = 0 dB.
- **PEAK REDUCTION**: cuánto se comprime (0-100).
- **COMPRESS / LIMIT**: ratio ~3:1 (suave) o ~12:1 (limitador).
- **METER GR / OUT**: el VU muestra reducción de ganancia o nivel de salida.
- **ANALOG**: saturación suave tipo válvula.
- **BYPASS**.
- **Presets**: flechas o clic en el nombre (voces, bajo, guitarras, teclas, batería, mix bus, master, parallel).

## Compilar en GitHub
1. Sube todo el contenido de esta carpeta a un repositorio (incluida la carpeta `.github`).
2. Ve a **Actions** → *Build La Pauta C2 (Windows VST3)* (corre solo al hacer push).
3. Descarga el artefacto `LaPautaC2-Installer` (trae `LaPautaC2-Setup.exe`).
4. Ejecuta el instalador: copia el VST3 a `C:\Program Files\Common Files\VST3` solo.
