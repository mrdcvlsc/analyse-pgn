#pragma once

#include <filesystem>

// a file that is written under a temporary name in its own folder, and gets its real name once it is complete. a
// run that fails or is stopped never leaves half a file, and keeps the file of an earlier run.
class OutputFile {
  public:
    explicit OutputFile(const std::filesystem::path &path);
    ~OutputFile(); // deletes the temporary file, unless it was committed

    OutputFile(const OutputFile &)            = delete;
    OutputFile &operator=(const OutputFile &) = delete;

    // write the content here, and close the file before commit()
    const std::filesystem::path &temporary_path() const { return temporary_path_; }

    // gives the file its real name, in place of a file that has it already. throws std::runtime_error.
    void commit();

  private:
    std::filesystem::path path_;
    std::filesystem::path temporary_path_;
};

// throws std::runtime_error when an OutputFile for `path` could not be written, and leaves everything as it was
void require_writable(const std::filesystem::path &path);
