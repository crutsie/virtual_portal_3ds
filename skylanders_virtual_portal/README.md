# Skylanders Virtual Portal 3DS (.3gx · Luma3DS)

Plugin modular en C++ para **CTRPluginFramework + Luma3DS** que implementa el menú nativo **"Skylanders Virtual Portal"**, explorador de dumps en `/3ds/Skylanders/`, cargador MIFARE 1K no destructivo en RAM, máquina de estados del Portal of Power (`R`, `A`, `S`, `Q`, `W`) e interceptación experimental IPC sobre `svcSendSyncRequest` para `ir:u` / `ir:USER`.

## Estado técnico honesto (sin pruebas en hardware todavía)
- **Transporte físico real en 3DS:** A diferencia de Wii U (`re_nsyshid` sobre USB HID), Nintendo 3DS usa el puerto **Infrarrojo (IrDA-SIR)** mediante los servicios `ir:u` o `ir:USER`.
- **Enlazado estático en 3DS:** Los juegos enlazan estáticamente `nn::ir`, por lo que `ir_hook.cpp` localiza stubs `svc 0x32` (`svcSendSyncRequest`) en `.text` para detectar qué servicio IR abre el juego.
- **Verificación pendiente en hardware:** Los puntos marcados con `TODO (Hardware Verification)` en `source/ir_hook.cpp` requieren capturar trazas reales con `IR IPC Trace Log: ON` en cada uno de los 3 juegos (*Spyro's Adventure*, *Giants*, *SuperChargers Racing*) para validar el framing IrDA-SIR / IrNop exacto antes de confirmar detección en partida.

## Opción A — Compilación con devkitPro (devkitARM + CTRPluginFramework + 3gxtool)
1. Instala **devkitPro** (`3ds-dev`):
   - **Windows:** descarga `devkitProUpdater.exe` (`github.com/devkitPro/installer/releases`), marca `3DS Development`, abre **devkitPro MSYS2** y ejecuta `pacman -Syu && pacman -S 3ds-dev git make`.
   - **Linux / macOS:** instala `dkp-pacman` (`devkitpro.org/wiki/Getting_Started`) y ejecuta `sudo dkp-pacman -Syu && sudo dkp-pacman -S 3ds-dev git make`.
2. Compila e instala `3gxtool` y `CTRPluginFramework` (desde la carpeta padre):
```bash
git clone --depth=1 https://github.com/PabloMK7/3gxtool.git
make -C 3gxtool && cp 3gxtool/3gxtool $DEVKITPRO/tools/bin/
git clone --depth=1 https://github.com/PabloMK7/CTRPluginFramework.git
make -C CTRPluginFramework/Library -j4 && make -C CTRPluginFramework/Library install
```
3. Copia `3gx.ld`, entra en esta carpeta y crea el binario `.3gx`:
```bash
cp -f ../CTRPluginFramework/Library/3gx.ld ./3gx.ld 2>/dev/null || true
make
ls -lh skylanders_virtual_portal.3gx
```

## Opción B — Docker o GitHub Actions (sin configurar MSYS2)
- Con Docker: usa la imagen oficial `devkitpro/devkitarm:latest`.
- En la nube: sube este proyecto a GitHub y ejecuta el workflow incluido en `.github/workflows/build-3gx.yml`.

## Opción C — Compilación SIN devkitPro (Arm GNU Toolchain)
1. Instala **Arm GNU Toolchain** (`arm-none-eabi-gcc` / `arm-none-eabi-g++`) desde `developer.arm.com`, además de `git`, `make` y `g++` nativo.
2. Compila `3gxtool`, `libctru` y `CTRPluginFramework` dentro de `deps/`:
```bash
mkdir -p deps && cd deps
git clone https://github.com/PabloMK7/3gxtool.git && make -C 3gxtool
git clone https://github.com/devkitPro/libctru.git
make -C libctru PREFIX=arm-none-eabi- ARCH="-march=armv6k -mtune=mpcore -mfloat-abi=hard -mfpu=vfp -mtp=soft"
git clone https://github.com/PabloMK7/CTRPluginFramework.git
make -C CTRPluginFramework/Library PREFIX=arm-none-eabi- CTRULIB="$PWD/libctru"
cd .. && make CTRULIB="$PWD/deps/libctru" CTRPF_DIR="$PWD/deps/CTRPluginFramework/Library" THREEXTOOL="$PWD/deps/3gxtool/3gxtool"
```

## Instalación en SD (Luma3DS v13.0+)
1. En la consola 3DS no necesitas instalar devkitPro ni CTRPF: actualiza **Luma3DS** (`sdmc:/boot.firm`, v13.0+ desde Universal-Updater o LumaTeam/Luma3DS).
2. Crea la carpeta `sdmc:/3ds/Skylanders/` y coloca ahí tus dumps de 1024 bytes (`.bin`, `.dmp`, `.dump`, `.sky`).
3. Copia `skylanders_virtual_portal.3gx` a `sdmc:/luma/plugins/default.3gx` (o a `sdmc:/luma/plugins/<TitleID>/skylanders_virtual_portal.3gx` para cada juego objetivo).
4. En la 3DS abre **Rosalina** (`L + D-Pad Abajo + Select`) y activa **Plugin Loader: [Enabled]**.
5. Inicia el juego y pulsa `Select` para abrir el menú CTRPluginFramework.
