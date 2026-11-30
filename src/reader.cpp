//
// Created by Abhishek Jalkhare on 23-11-2026.
//

#include <atomic>
#include <fstream>
#include <ios>
#include <mutex>
#include <queue>
#include <string>
#include <boost/program_options/detail/cmdline.hpp>

#include "../Copy_Tool.h"


void read(const std::string& srcPath, SharedState& state)
{
    std::queue<Chunk>& rbuffer = state.rbuffer;
    std::queue<Chunk>& fbuffer = state.fbuffer;
    std::atomic<bool>& stop_read = state.stop_read;
    bool& done_reading = state.done_reading;
    std::mutex& mtx = state.mtx;
    std::condition_variable& cv = state.cv;

    struct Guard
    {
        std::mutex& mtx;
        std::condition_variable& cv;
        bool& done_reading;
        ~Guard()
        {
            {
                std::lock_guard<std::mutex> lock(mtx);
                done_reading = true;
            }
            cv.notify_all();
        }

    } guard(mtx, cv, done_reading);
    std::ifstream src;
    src.rdbuf()->pubsetbuf(nullptr, 0);   // unbuffered; must be called BEFORE open()
    src.open(srcPath, std::ios::binary);
    if (!src.is_open())
    {
        throw std::runtime_error("Unable to open file for reading");
    }

    // A struct that acts as a guard whenever the function throws it sets done to true then exits
    Chunk chunk;
    bool have = false;
    while (src && !stop_read)
    {

        {
            std::unique_lock<std::mutex> lock(mtx);
            if (have)
            {
                rbuffer.push(std::move(chunk));
                have = false;
                cv.notify_one();
            }

            cv.wait(lock, [&]()
            {
                return  !fbuffer.empty() || stop_read;
            });
            if (stop_read) break;
            chunk = std::move(fbuffer.front());
            fbuffer.pop();
        }
        src.read(chunk.data.data(), chunk.data.size());
        chunk.size = src.gcount();
        if (chunk.size <= 0 ) break;
        have = true;
    }
    if (have) // partial chunk
    {
        std::lock_guard<std::mutex> lock(mtx);
        rbuffer.push(std::move(chunk));
    }
    if (src.bad())
    {
        throw std::runtime_error("I/O error while reading file");
    }

}

