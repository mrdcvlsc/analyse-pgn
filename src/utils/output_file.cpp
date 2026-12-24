#include "output_file.hpp"

#include "messages.hpp"

#include <fstream>
#include <iomanip>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>

namespace {

// a short name, so that its path is not longer than the one of the output file: windows limits its length
std::string random_name() {
    std::ostringstream name;
    name << '~' << std::hex << std::setw(8) << std::setfill('0') << std::random_device{}() << ".tmp";
    return name.str();
}

} // namespace

OutputFile::OutputFile(const std::filesystem::path &path)
    : path_(path), temporary_path_(path.parent_path() / random_name()) {}

OutputFile::~OutputFile() {
    std::error_code ignored; // it does not exist after commit()
    std::filesystem::remove(temporary_path_, ignored);
}

void OutputFile::commit() {
    std::error_code rename_ec;
    std::filesystem::rename(temporary_path_, path_, rename_ec);

    if (rename_ec) {
        throw std::runtime_error("unable to write '" + printable(path_) + "': " + rename_ec.message());
    }
}

void require_writable(const std::filesystem::path &path) {
    const bool exists = std::filesystem::exists(path);
    const OutputFile output(path);

    // opening the file itself to append changes nothing in it. it also creates the file, which checks its name.
    const bool file_opens   = std::ofstream(path, std::ios::app).is_open();
    const bool folder_opens = std::ofstream(output.temporary_path()).is_open();

    if (!exists) {
        std::error_code ignored;
        std::filesystem::remove(path, ignored);
    }

    if (!file_opens || !folder_opens) {
        throw std::runtime_error(
            "cannot write '" + printable(path) + "', check the folder and the length of its path");
    }
}
