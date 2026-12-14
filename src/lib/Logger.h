#pragma once

#include <fstream>
#include <sstream>
#include <string>
#include <string_view>

namespace sdl2w {

#define LOG(level) sdl2w::Logger().get(sdl2w::LogType::level)
#define LOG_LINE(level)                                                        \
  sdl2w::Logger().get(sdl2w::LogType::level, __FILE__, __LINE__)
#define LOG_ENDL sdl2w::Logger::endl
#define THROW_RUNTIME_ERROR(msg)                                               \
  sdl2w::Logger::throwRuntimeError((msg), __FILE__, __LINE__)

enum LogType { DEBUG, INFO, WARN, ERROR };

class Logger {
public:
  static const std::string endl;
  static LogType logLevel;
  static bool disabled;
  static bool colorEnabled;
  static bool logToFile;
  static std::fstream logFile;
  static LogType localLogLevel;

  Logger() { localLogLevel = DEBUG; };
  virtual ~Logger();
  std::ostringstream& get(LogType level = INFO);
  std::ostringstream& get(LogType level, const char* file, int line);
  std::ostringstream os;
  std::string getLabel(LogType type);
  static void setLogToFile(bool logToFile, std::string_view logPath = "");
  static void setLogLevel(LogType level);

  int printf(const char* format, ...);

  static std::string getStackTrace();
  [[noreturn]] static void throwRuntimeError(std::string_view msg);
  [[noreturn]] static void
  throwRuntimeError(std::string_view msg, const char* file, int line);
};

} // namespace sdl2w
