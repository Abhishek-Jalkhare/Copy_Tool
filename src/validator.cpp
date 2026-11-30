//
// Created by AbhishekJalkhare on 25-11-2026.
//

#include <filesystem>
#include <system_error>

#include "../Copy_Tool.h"

namespace fs = std::filesystem;
void validate(const parser_params& params)
{
    std::error_code ec; // to use the the error_code overloads of fs methods which does
                        // not throw any exception because we will throw our exception with
                        // custom msg

    if (params.chunk_size <= 0 )
        throw std::invalid_argument("chunk_size must be greater than 0.");

    const fs::file_status srcStatus = fs::status(params.srcPath, ec);

    if (srcStatus.type() == fs::file_type::not_found)
        throw std::invalid_argument("Source does not exist: " + params.srcPath);

    if (ec)   // a real failure, not just "not found"
        throw std::invalid_argument("Cannot access source '" + params.srcPath + "': " + ec.message());

    if (!fs::is_regular_file(srcStatus))
        throw std::invalid_argument("Source is not a regular file: " + params.srcPath);

    ec.clear();
    const fs::file_status dstStatus = fs::status(params.dstPath, ec);

    if (dstStatus.type() == fs::file_type::not_found)
        return;   // nothing there yet, so nothing more to check

    if (ec)
        throw std::invalid_argument("Cannot access destination '" + params.dstPath + "': " + ec.message());

    if (fs::is_directory(dstStatus))
        throw std::invalid_argument("Destination is a directory: " + params.dstPath);

    ec.clear();

    const bool same = fs::equivalent(params.srcPath, params.dstPath, ec);
    if (ec)
        throw std::invalid_argument("Cannot compare source and destination: " + ec.message());
    if (same)
        throw std::invalid_argument("Source and destination are the same file");

    if (!params.force)
        throw std::invalid_argument("Destination exists (use -f to overwrite): " + params.dstPath);
}