#pragma once

#if defined(_WIN32) || defined(_WIN64)
#define WIN32_LEAN_AND_MEAN
#endif

#include <boost/asio.hpp>
#include <boost/filesystem/path.hpp>
#include <boost/process.hpp>
#include <boost/system/error_code.hpp>

#include <filesystem>
#include <string>

namespace process = boost::process;
namespace asio    = boost::asio;
using error_code  = boost::system::error_code;

// boost.process takes boost::filesystem paths. this builds one from the native string (wide on windows), so no
// character is lost to a narrow code page on the way to the child process.
boost::filesystem::path to_process_path(const std::filesystem::path &path);

// a file as an argument of another program. a name that starts with '-' would be read as an option (pgn-extract takes
// "-omine.pgn" as "write to mine.pgn"), so it is given as "./-omine.pgn"
std::string to_file_argument(const std::filesystem::path &path);

// windows: gives apgn a standard output and error when it has none (it was started without a console), since the
// programs it starts inherit them and would not start otherwise. call it once, before anything else.
void open_missing_standard_handles();

void check_for_error(const std::string &msg, process::process &child_process, const error_code &ec);

std::string readline_child_stdout(asio::streambuf &child_stdout_buf);