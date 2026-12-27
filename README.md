# eeprom-24lc32a-storage

Mini system plików i warstwowe sterowniki w języku **C++20** na **Raspberry Pi 5** do obsługi zewnętrznej pamięci EEPROM **24LC32A** (4 KB) po magistrali **I2C** ze sprzętową ochroną przed zapisem (**WP**) przez **libgpiod v2**.

---

## Architektura projektu

Projekt podzielony jest na niezależne warstwy (oddzielne biblioteki statyczne w `CMakeLists.txt`):

- **`src/drivers/bus/i2c/` (`I2CDriver`)** — ogólny sterownik magistrali I2C na bazie Linux `i2c-dev` (`Probe`, `Write`, `Read`, `WriteRead` z `I2C_RDWR` / *Repeated START*).
- **`src/drivers/bus/gpio/` (`GpioDriver`)** — ogólny sterownik GPIO na `libgpiod` v2 z mapą zarejestrowanych pinów (`RegisterPin`, `ReadPin`, `WritePin`) i przywracaniem stanu początkowego w destruktorze.
- **`src/drivers/device/eeprom24LC32A/` (`Eeprom24LC32A`)** — sterownik układu 24LC32A ukrywający 2-bajtowe adresowanie Big-Endian, automatyczny podział zapisów na strony 32 B, *ACK polling*, pomijanie niezmienionych stron (*read-before-write*) oraz sterowanie pinem `WP` (domyślnie `HIGH` — zapis zablokowany).
- **`src/storage/` (`EepromStorage`, `Crc`, `data_types/`)** — binarny układ 4 KB, automatyczne wykrywanie stanu inicjalizacji (`mount` / `format` / `formatConfig` / `clearLogs`), konfiguracja z CRC-16, bufor kołowy logów z CRC-8 i arytmetyką modularną `seq` (RFC 1982) oraz 28 testów jednostkowych **GoogleTest**.
- **`src/cli/` (`EepromCli`)** — interaktywny interfejs tekstowy do zarządzania pamięcią, konfiguracją, logami i podglądu hexdump.

---

## Binarny układ pamięci (4096 B = 128 stron × 32 B)

| Partycja | Zakres adresów | Rozmiar | Opis |
| :--- | :--- | :--- | :--- |
| **Superblock** | `0x0000 – 0x001F` | 32 B (1 strona) | Sygnatura `"WIMU"`, wersja, offsety i rozmiary partycji, **CRC-16/CCITT-FALSE**. |
| **ConfigBlock** | `0x0020 – 0x009F` | 128 B (4 strony) | `device_name[16]`, `temp_warn_c`, `log_interval_sec`, `min_log_level`, zapas `reserved[103]`, **CRC-16/CCITT-FALSE**. |
| **Bufor logów** | `0x00A0 – 0x0FFF` | 3936 B (123 strony) | Bufor kołowy: **246 rekordów × 16 B** (`timestamp`, `seq`, spakowane bitowo `meta` `[event_type | level]`, `payload[8]`, **CRC-8/SMBUS**). |

Szczegółowa specyfikacja binarna znajduje się w [docs/Struktura pamięci/struktura_pamieci.tex](docs/Struktura%20pami%C4%99ci/struktura_pamieci.tex).

---

## Podłączenie sprzętowe (Raspberry Pi 5)

| Pin fizyczny | Funkcja / GPIO | Sygnał 24LC32A | Uwagi |
| :--- | :--- | :--- | :--- |
| **1** | `3.3V` | `VCC` | Zasilanie (dioda sygnalizacyjna przez rezystor 220 $\Omega$) |
| **3** | `GPIO2` (`SDA`) | `SDA` | Magistrala `/dev/i2c-1`, adres układu `0x50` |
| **5** | `GPIO3` (`SCL`) | `SCL` | Magistrala `/dev/i2c-1` |
| **9** | `GND` | `GND`, `A0`, `A1`, `A2` | Masa |
| **11** | `GPIO17` | `WP` | Write Protect (`/dev/gpiochip0`, dioda stanu przez rezystor 220 $\Omega$) |

> **Uwaga:** Pin fizyczny **7 (`GPIO4`)** należy pozostawić wolny — jest zarezerwowany przez przycisk zasilania obudowy Argon.

---

## Wymagane zależności na Raspberry Pi 5

1. **Instalacja kompilatora, CMake oraz bibliotek GPIO/I2C:**
   ```bash
   sudo apt update
   sudo apt install -y build-essential cmake pkg-config gpiod libgpiod-dev i2c-tools
   ```

2. **Włączenie interfejsu I2C:**
   ```bash
   sudo raspi-config
   # Interface Options -> I2C -> Enable
   ```

3. **Uprawnienia użytkownika do magistrali I2C i GPIO** (wymagane ponowne zalogowanie):
   ```bash
   sudo usermod -aG i2c,gpio $USER
   ```

4. **Szybka weryfikacja sprzętowa (opcjonalnie):**
   ```bash
   i2cdetect -y 1   # układ 24LC32A pod adresem 0x50
   gpiodetect       # kontroler pinctrl-rp1 pod gpiochip0
   ```

---

## Kompilacja, testy i uruchomienie

### 1. Zdalnie z systemu Windows (przez `Taskfile`)

Wymaga zainstalowanego [Task](https://taskfile.dev/) oraz dostępu SSH do Raspberry Pi 5 (domyślny host: `wiktor@skynet.local`):

```powershell
task run           # synchronizacja, kompilacja i uruchomienie interaktywnego CLI na RPi 5
task test          # kompilacja i uruchomienie testów jednostkowych GoogleTest (ctest) na RPi 5
task build         # synchronizacja i kompilacja CMake na RPi 5
task sync          # przesłanie plików projektu na RPi 5
task sync-headers  # pobranie nagłówków Linuksa/RPi 5 do .rpi-sysroot (dla IntelliSense na Windows)
task clean         # usunięcie katalogu build na RPi 5
task docs          # kompilacja dokumentacji LaTeX w katalogu docs/
```

Nadpisanie hosta SSH:
```powershell
task run RPI_HOST=uzytkownik@adres_ip
```

### 2. Lokalnie na Raspberry Pi 5

```bash
mkdir -p build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
cmake --build . -j$(nproc)
ctest --output-on-failure -V
./eeprom_app
```

---

## Komendy interaktywnego CLI (`eeprom>`)

| Komenda | Opis |
| :--- | :--- |
| `status` | Wyświetla Superblock i zajętość bufora logów (`X/246`). |
| `mount` | Ponownie montuje i waliduje pamięć EEPROM. |
| `format` | Czyści całą pamięć i zapisuje nowy Superblock oraz domyślny ConfigBlock. |
| `format-config` | Przywraca domyślną konfigurację bez kasowania logów. |
| `clear-logs` | Czyści wyłącznie bufor logów (`0xFF`). |
| `config` | Wyświetla aktualny `ConfigBlock`. |
| `config set <name\|temp\|interval\|level> <val>` | Zmienia parametr konfiguracji, przelicza CRC-16 i zapisuje log `CONFIG_CHANGED`. |
| `log cpu` | Odczytuje temperaturę CPU z `/sys/class/thermal/thermal_zone0/temp` i zapisuje `CPU_TEMP` lub `CPU_TEMP_WARN`. |
| `log <level> <event> [float_val]` | Ręcznie dodaje wpis (np. `log warn temp 52.3`, `log info boot`). |
| `logs [limit]` | Wyświetla logi w kolejności chronologicznej (lub ostatnie `N`). |
| `dump [offset] [len]` / `dump all` | Wyświetla podgląd szesnastkowy + ASCII pamięci EEPROM. |
| `help` / `exit` | Pomoc / zakończenie programu. |
