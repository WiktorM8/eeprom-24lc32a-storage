#include "cli/eepromCli.h"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

EepromCli::EepromCli(EepromStorage& storage) : storage(storage) {}

std::string EepromCli::toLower(std::string s) {
    for (char& c : s) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return s;
}

const char* EepromCli::mountStatusToString(MountStatus status) {
    switch (status) {
        case MountStatus::OK:               return "OK";
        case MountStatus::UNINITIALIZED:    return "UNINITIALIZED (empty 0xFF)";
        case MountStatus::CORRUPTED:        return "CORRUPTED (bad Superblock)";
        case MountStatus::CORRUPTED_CONFIG: return "CORRUPTED_CONFIG (bad ConfigBlock)";
        case MountStatus::IO_ERROR:         return "IO_ERROR (I2C read error)";
    }
    return "UNKNOWN";
}

const char* EepromCli::logLevelToString(LogLevel level) {
    switch (level) {
        case LogLevel::DEBUG:    return "DEBUG";
        case LogLevel::INFO:     return "INFO";
        case LogLevel::WARNING:  return "WARN";
        case LogLevel::ERROR:    return "ERROR";
        case LogLevel::CRITICAL: return "CRIT";
    }
    return "?";
}

const char* EepromCli::eventTypeToString(EventType type) {
    switch (type) {
        case EventType::BOOT:             return "BOOT";
        case EventType::CPU_TEMP:         return "CPU_TEMP";
        case EventType::CPU_TEMP_WARNING: return "CPU_TEMP_WARN";
        case EventType::CONFIG_CHANGED:   return "CONFIG_CHANGED";
    }
    return "UNKNOWN";
}

std::optional<LogLevel> EepromCli::parseLogLevel(const std::string& token) {
    std::string t = toLower(token);
    if (t == "0" || t == "debug")                  return LogLevel::DEBUG;
    if (t == "1" || t == "info")                   return LogLevel::INFO;
    if (t == "2" || t == "warn" || t == "warning") return LogLevel::WARNING;
    if (t == "3" || t == "err" || t == "error")    return LogLevel::ERROR;
    if (t == "4" || t == "crit" || t == "critical") return LogLevel::CRITICAL;
    return std::nullopt;
}

std::optional<EventType> EepromCli::parseEventType(const std::string& token) {
    std::string t = toLower(token);
    if (t == "0" || t == "boot")                                    return EventType::BOOT;
    if (t == "1" || t == "temp" || t == "cpu_temp")                 return EventType::CPU_TEMP;
    if (t == "2" || t == "temp_warn" || t == "cpu_temp_warning")    return EventType::CPU_TEMP_WARNING;
    if (t == "3" || t == "config" || t == "config_changed")         return EventType::CONFIG_CHANGED;
    return std::nullopt;
}

std::optional<float> EepromCli::readCpuTempC() {
    std::ifstream file("/sys/class/thermal/thermal_zone0/temp");
    if (!file.is_open()) {
        return std::nullopt;
    }

    int millidegrees = 0;
    if (!(file >> millidegrees)) {
        return std::nullopt;
    }

    return static_cast<float>(millidegrees) / 1000.0f;
}

std::string EepromCli::formatTimestamp(uint32_t ts) {
    std::time_t raw = static_cast<std::time_t>(ts);
    std::tm tm_buf{};
    localtime_r(&raw, &tm_buf);

    std::ostringstream oss;
    oss << std::put_time(&tm_buf, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

void EepromCli::printHelp() const {
    std::cout
        << "\nCommands:\n"
        << "  status                              - show superblock and log usage\n"
        << "  mount                               - mount EEPROM\n"
        << "  format                              - erase and format entire EEPROM\n"
        << "  format-config                       - reset config to defaults\n"
        << "  clear-logs                          - clear log buffer\n"
        << "  config                              - show current config\n"
        << "  config set name <value>             - set device name (max 15 chars)\n"
        << "  config set temp <value>             - set temp_warn_c (float)\n"
        << "  config set interval <seconds>       - set log_interval_sec\n"
        << "  config set level <level>            - set min_log_level (debug/info/warn/error/crit)\n"
        << "  log cpu                             - read RPi CPU temp and save log\n"
        << "  log <level> <event> [float_val]     - add log (e.g. log warn temp 52.3)\n"
        << "                                        events: boot, temp, temp_warn, config\n"
        << "  logs [limit]                        - show logs (optionally last N)\n"
        << "  dump [offset] [len] | dump all      - hex dump (default: 0 256)\n"
        << "  help                                - show help\n"
        << "  exit / quit                         - exit\n\n";
}

bool EepromCli::handleStatus() {
    auto sb_opt = storage.getSuperblock();
    if (!sb_opt.has_value()) {
        std::cout << "[STATUS] Not mounted (use 'mount' or 'format').\n";
        return false;
    }

    const Superblock& sb = sb_opt.value();
    auto logs_opt = storage.readLogs();
    size_t used_logs = logs_opt.has_value() ? logs_opt->size() : 0;
    uint16_t max_logs = sb.log_size / sb.log_record_size;

    std::cout << "=== Superblock ===\n";
    std::cout << "  Magic:       " << std::string(sb.magic_bytes, 4) << "\n";
    std::cout << "  Version:     " << static_cast<int>(sb.version) << "\n";
    std::cout << "  Page / Size: " << sb.page_size << " B / " << sb.total_size << " B\n";
    std::cout << "  Config:      0x" << std::hex << std::setw(4) << std::setfill('0') << sb.config_offset
              << std::dec << " (" << sb.config_size << " B)\n";
    std::cout << "  Logs:        0x" << std::hex << std::setw(4) << std::setfill('0') << sb.log_offset
              << std::dec << " (" << sb.log_size << " B, " << used_logs << "/" << max_logs << " records, "
              << sb.log_record_size << " B each)\n";
    std::cout << "  CRC-16:      0x" << std::hex << std::setw(4) << std::setfill('0') << sb.crc
              << std::dec << "\n";
    return true;
}

bool EepromCli::handleMount() {
    MountStatus status = storage.mount();
    std::cout << "[MOUNT] Status: " << mountStatusToString(status) << "\n";
    return status == MountStatus::OK;
}

bool EepromCli::handleFormat() {
    std::cout << "[FORMAT] Formatting EEPROM...\n";
    if (!storage.format()) {
        std::cerr << "[FORMAT] Failed.\n";
        return false;
    }
    std::cout << "[FORMAT] Done.\n";
    return handleMount();
}

bool EepromCli::handleFormatConfig() {
    if (!storage.formatConfig()) {
        std::cerr << "[FORMAT-CONFIG] Failed.\n";
        return false;
    }
    std::cout << "[FORMAT-CONFIG] Done.\n";
    return handleMount();
}

bool EepromCli::handleClearLogs() {
    if (!storage.clearLogs()) {
        std::cerr << "[CLEAR-LOGS] Failed (not mounted or I2C error).\n";
        return false;
    }
    std::cout << "[CLEAR-LOGS] Done.\n";
    return true;
}

bool EepromCli::handleConfig(const std::vector<std::string>& args) {
    auto cfg_opt = storage.getConfig();
    if (!cfg_opt.has_value()) {
        std::cerr << "[CONFIG] Read failed (not mounted or corrupted).\n";
        return false;
    }

    if (args.size() == 1) {
        const ConfigBlock& cb = cfg_opt.value();
        std::cout << "=== ConfigBlock ===\n";
        std::cout << "  device_name:      " << cb.device_name << "\n";
        std::cout << "  temp_warn_c:      " << std::fixed << std::setprecision(1) << cb.temp_warn_c << " C\n";
        std::cout << "  log_interval_sec: " << cb.log_interval_sec << " s\n";
        std::cout << "  min_log_level:    " << logLevelToString(static_cast<LogLevel>(cb.min_log_level))
                  << " (" << static_cast<int>(cb.min_log_level) << ")\n";
        std::cout << "  CRC-16:           0x" << std::hex << std::setw(4) << std::setfill('0') << cb.crc
                  << std::dec << "\n";
        return true;
    }

    if (args.size() == 4 && toLower(args[1]) == "set") {
        ConfigBlock cb = cfg_opt.value();
        std::string key = toLower(args[2]);
        const std::string& val = args[3];

        try {
            if (key == "name" || key == "device_name") {
                std::memset(cb.device_name, 0, sizeof(cb.device_name));
                std::strncpy(cb.device_name, val.c_str(), sizeof(cb.device_name) - 1);
            } else if (key == "temp" || key == "temp_warn_c") {
                cb.temp_warn_c = std::stof(val);
            } else if (key == "interval" || key == "log_interval_sec") {
                unsigned long parsed = std::stoul(val);
                if (parsed > 65535) {
                    std::cerr << "[CONFIG] Interval must be 0..65535.\n";
                    return false;
                }
                cb.log_interval_sec = static_cast<uint16_t>(parsed);
            } else if (key == "level" || key == "min_log_level") {
                auto lvl = parseLogLevel(val);
                if (!lvl.has_value()) {
                    std::cerr << "[CONFIG] Unknown level: " << val << " (debug/info/warn/error/crit).\n";
                    return false;
                }
                cb.min_log_level = static_cast<uint8_t>(lvl.value());
            } else {
                std::cerr << "[CONFIG] Unknown key: " << key << " (name, temp, interval, level).\n";
                return false;
            }
        } catch (const std::exception&) {
            std::cerr << "[CONFIG] Invalid value: " << val << "\n";
            return false;
        }

        if (!storage.saveConfig(cb)) {
            std::cerr << "[CONFIG] Save failed.\n";
            return false;
        }

        storage.appendLog(LogLevel::INFO, EventType::CONFIG_CHANGED);
        std::cout << "[CONFIG] Saved " << key << " = " << val << "\n";
        return true;
    }

    std::cerr << "Usage: config | config set <name|temp|interval|level> <value>\n";
    return false;
}

bool EepromCli::handleLog(const std::vector<std::string>& args) {
    if (args.size() == 2 && toLower(args[1]) == "cpu") {
        auto temp_opt = readCpuTempC();
        if (!temp_opt.has_value()) {
            std::cerr << "[LOG] Failed to read CPU temperature.\n";
            return false;
        }

        auto cfg_opt = storage.getConfig();
        if (!cfg_opt.has_value()) {
            std::cerr << "[LOG] Not mounted.\n";
            return false;
        }

        float temp = temp_opt.value();
        bool is_warn = (temp >= cfg_opt->temp_warn_c);
        LogLevel level = is_warn ? LogLevel::WARNING : LogLevel::INFO;
        EventType type = is_warn ? EventType::CPU_TEMP_WARNING : EventType::CPU_TEMP;

        uint8_t payload[sizeof(float)]{};
        std::memcpy(payload, &temp, sizeof(float));

        if (!storage.appendLog(level, type, payload)) {
            std::cerr << "[LOG] Write failed.\n";
            return false;
        }

        std::cout << "[LOG] CPU temp: " << std::fixed << std::setprecision(1) << temp
                  << " C [" << logLevelToString(level) << " / " << eventTypeToString(type) << "]\n";
        return true;
    }

    if (args.size() < 3 || args.size() > 4) {
        std::cerr << "Usage: log cpu | log <level> <event> [float_value]\n";
        return false;
    }

    auto level_opt = parseLogLevel(args[1]);
    if (!level_opt.has_value()) {
        std::cerr << "[LOG] Unknown level: " << args[1] << " (debug/info/warn/error/crit).\n";
        return false;
    }

    auto event_opt = parseEventType(args[2]);
    if (!event_opt.has_value()) {
        std::cerr << "[LOG] Unknown event: " << args[2] << " (boot/temp/temp_warn/config).\n";
        return false;
    }

    std::vector<uint8_t> payload;
    if (args.size() == 4) {
        try {
            float val = std::stof(args[3]);
            payload.resize(sizeof(float));
            std::memcpy(payload.data(), &val, sizeof(float));
        } catch (const std::exception&) {
            std::cerr << "[LOG] Invalid float: " << args[3] << "\n";
            return false;
        }
    }

    if (!storage.appendLog(level_opt.value(), event_opt.value(), payload)) {
        std::cerr << "[LOG] Write failed (not mounted or I2C error).\n";
        return false;
    }

    std::cout << "[LOG] Added [" << logLevelToString(level_opt.value())
              << " / " << eventTypeToString(event_opt.value()) << "]";
    if (args.size() == 4) {
        std::cout << " val=" << args[3];
    }
    std::cout << "\n";
    return true;
}

bool EepromCli::handleLogs(const std::vector<std::string>& args) {
    auto logs_opt = storage.readLogs();
    if (!logs_opt.has_value()) {
        std::cerr << "[LOGS] Read failed (not mounted or I2C error).\n";
        return false;
    }

    const auto& logs = logs_opt.value();
    if (logs.empty()) {
        std::cout << "[LOGS] No logs.\n";
        return true;
    }

    size_t start_idx = 0;
    if (args.size() >= 2) {
        try {
            size_t limit = std::stoul(args[1]);
            if (limit < logs.size()) {
                start_idx = logs.size() - limit;
            }
        } catch (const std::exception&) {
            std::cerr << "[LOGS] Invalid limit: " << args[1] << "\n";
            return false;
        }
    }

    std::cout << "SEQ   | TIMESTAMP           | LEVEL | EVENT          | PAYLOAD      | CRC\n";
    std::cout << "------+---------------------+-------+----------------+--------------+-----\n";

    for (size_t i = start_idx; i < logs.size(); ++i) {
        const LogRecord& rec = logs[i];
        EventType ev = rec.GetEventType();
        LogLevel lvl = rec.GetLogLevel();

        std::ostringstream payload_str;
        if (ev == EventType::CPU_TEMP || ev == EventType::CPU_TEMP_WARNING) {
            float val = 0.0f;
            std::memcpy(&val, rec.payload, sizeof(float));
            payload_str << std::fixed << std::setprecision(1) << val << " C";
        } else {
            bool any_nonzero = false;
            for (uint8_t b : rec.payload) {
                if (b != 0) {
                    any_nonzero = true;
                    break;
                }
            }
            if (!any_nonzero) {
                payload_str << "-";
            } else {
                for (size_t b = 0; b < 4; ++b) {
                    payload_str << std::hex << std::setw(2) << std::setfill('0')
                                << static_cast<int>(rec.payload[b]) << " ";
                }
            }
        }

        std::cout << std::left << std::setw(5) << std::setfill(' ') << rec.seq << " | "
                  << formatTimestamp(rec.timestamp) << " | "
                  << std::setw(5) << logLevelToString(lvl) << " | "
                  << std::setw(14) << eventTypeToString(ev) << " | "
                  << std::setw(12) << payload_str.str() << " | "
                  << "0x" << std::right << std::hex << std::setw(2) << std::setfill('0')
                  << static_cast<int>(rec.crc) << std::dec << std::setfill(' ') << "\n";
    }

    std::cout << "Shown: " << (logs.size() - start_idx) << " (total: " << logs.size() << ")\n";
    return true;
}

bool EepromCli::handleDump(const std::vector<std::string>& args) {
    auto mem_opt = storage.dumpMemory();
    if (!mem_opt.has_value()) {
        std::cerr << "[DUMP] Read failed.\n";
        return false;
    }

    const auto& mem = mem_opt.value();
    size_t offset = 0;
    size_t length = 256;

    try {
        if (args.size() == 2 && toLower(args[1]) == "all") {
            offset = 0;
            length = mem.size();
        } else {
            if (args.size() >= 2) {
                offset = std::stoul(args[1], nullptr, 0);
            }
            if (args.size() >= 3) {
                length = std::stoul(args[2], nullptr, 0);
            }
        }
    } catch (const std::exception&) {
        std::cerr << "Usage: dump [offset] [len] | dump all\n";
        return false;
    }

    if (offset >= mem.size()) {
        std::cerr << "[DUMP] Offset out of range (max 4095).\n";
        return false;
    }
    length = std::min(length, mem.size() - offset);

    for (size_t row = offset; row < offset + length; row += 16) {
        std::cout << "0x" << std::hex << std::setw(4) << std::setfill('0') << row << ": ";

        size_t row_len = std::min<size_t>(16, offset + length - row);
        for (size_t i = 0; i < 16; ++i) {
            if (i < row_len) {
                std::cout << std::setw(2) << std::setfill('0') << static_cast<int>(mem[row + i]) << " ";
            } else {
                std::cout << "   ";
            }
        }

        std::cout << "| ";
        for (size_t i = 0; i < row_len; ++i) {
            uint8_t ch = mem[row + i];
            std::cout << (std::isprint(ch) ? static_cast<char>(ch) : '.');
        }
        std::cout << std::dec << "\n";
    }

    return true;
}

bool EepromCli::executeArgs(const std::vector<std::string>& args) {
    if (args.empty()) {
        return true;
    }

    std::string cmd = toLower(args[0]);
    if (cmd == "help" || cmd == "?") {
        printHelp();
        return true;
    }
    if (cmd == "status")        return handleStatus();
    if (cmd == "mount")         return handleMount();
    if (cmd == "format")        return handleFormat();
    if (cmd == "format-config") return handleFormatConfig();
    if (cmd == "clear-logs")    return handleClearLogs();
    if (cmd == "config")        return handleConfig(args);
    if (cmd == "log")           return handleLog(args);
    if (cmd == "logs")          return handleLogs(args);
    if (cmd == "dump")          return handleDump(args);

    std::cerr << "Unknown command: '" << args[0] << "'. Type 'help'.\n";
    return false;
}

bool EepromCli::executeLine(const std::string& line) {
    std::istringstream iss(line);
    std::vector<std::string> args;
    std::string token;
    while (iss >> token) {
        args.push_back(token);
    }
    return executeArgs(args);
}

int EepromCli::runInteractive() {
    std::cout << "=== EEPROM 24LC32A Storage CLI ===\n";
    MountStatus status = storage.mount();
    std::cout << "[MOUNT] Status: " << mountStatusToString(status) << "\n";
    if (status == MountStatus::UNINITIALIZED || status == MountStatus::CORRUPTED) {
        std::cout << "Hint: run 'format' to initialize EEPROM.\n";
    } else if (status == MountStatus::CORRUPTED_CONFIG) {
        std::cout << "Hint: run 'format-config' to reset config without losing logs.\n";
    }
    std::cout << "Type 'help' for commands, 'exit' to quit.\n";

    std::string line;
    while (true) {
        std::cout << "eeprom> " << std::flush;
        if (!std::getline(std::cin, line)) {
            std::cout << "\n";
            break;
        }

        std::istringstream iss(line);
        std::string first;
        if (!(iss >> first)) {
            continue;
        }

        std::string cmd = toLower(first);
        if (cmd == "exit" || cmd == "quit") {
            break;
        }

        executeLine(line);
    }

    return 0;
}
