#pragma once

#include "storage/eepromStorage.h"

#include <string>
#include <vector>

class EepromCli {
 private:
    EepromStorage& storage;

    bool handleStatus();
    bool handleMount();
    bool handleFormat();
    bool handleFormatConfig();
    bool handleClearLogs();
    bool handleConfig(const std::vector<std::string>& args);
    bool handleLog(const std::vector<std::string>& args);
    bool handleLogs(const std::vector<std::string>& args);
    bool handleDump(const std::vector<std::string>& args);
    void printHelp() const;

    static std::string toLower(std::string s);
    static const char* mountStatusToString(MountStatus status);
    static const char* logLevelToString(LogLevel level);
    static const char* eventTypeToString(EventType type);
    static std::optional<LogLevel> parseLogLevel(const std::string& token);
    static std::optional<EventType> parseEventType(const std::string& token);
    static std::optional<float> readCpuTempC();
    static std::string formatTimestamp(uint32_t ts);

 public:
    explicit EepromCli(EepromStorage& storage);

    bool executeLine(const std::string& line);
    bool executeArgs(const std::vector<std::string>& args);
    int runInteractive();
};
