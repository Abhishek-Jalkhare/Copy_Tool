#include <atomic>
#include <fstream>
#include <mutex>
#include <queue>
#include <string>

#include "../Copy_Tool.h"

//
// Created by AbhishekJalkhare on 23-11-2026.
//
void write (const std::string& dstnPath ,SharedState& state )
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
        std::atomic<bool>& stop_reading;
        ~Guard()
        {
            {
                std::lock_guard<std::mutex> lock(mtx);
                stop_reading = true;
            }
            cv.notify_all();
        }
    } guard{mtx , cv , stop_read};
    std::ofstream dst;
    dst.rdbuf()->pubsetbuf(nullptr, 0);   // unbuffered; must be called BEFORE open()
    dst.open(dstnPath, std::ios::binary);
    if (!dst.is_open())
    {
        throw std::runtime_error("Unable to open file for writing: " + dstnPath);
    }
    Chunk chunk;
    bool have = false;
    while (true){
        {
            std::unique_lock<std::mutex> lock(mtx);
            if (have)
            {
                fbuffer.push(std::move(chunk));
                have = false;
                cv.notify_all();
            }
            cv.wait(lock, [&]()
            {
                return done_reading || !rbuffer.empty();
            });
            if (done_reading && rbuffer.empty())
            {
                break;
            }
            chunk = std::move(rbuffer.front());
            rbuffer.pop();
        }

        dst.write(chunk.data.data() , chunk.size);
        if (!dst)
        {
            throw std::runtime_error("I/O error while writing file");
        }
        have = true;
    }
    dst.flush();
    if (!dst)
    {
        throw std::runtime_error("failed to flush the file");
    }

}
