//
// Created by AbhishekJalkhare on 25-11-2026.
//
#include <string>
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <queue>
#include <optional>
#include <condition_variable>


#pragma once

struct Chunk
{
    std::vector<char> data;
    std::streamsize size = 0;
};


struct SharedState
{
    std::queue<Chunk> rbuffer;
    std::queue<Chunk> fbuffer;
    std::mutex mtx;
    std::condition_variable cv;
    bool done_reading = false;
    std::atomic<bool> stop_read{false};
};


struct parser_params
{
    const std::string srcPath;
    const std::string dstPath;
    const std::streamsize chunk_size;
    const std::size_t buffers;      // number of chunks circulating in the pipeline
    const bool force;
};

void read(const std::string& srcPath, SharedState& state);
void write(const std::string& dstPath, SharedState& state);
void validate(const parser_params& params);

std::optional<parser_params> parse(int argc, char* argv[]);

void copy_file(const parser_params& params );


