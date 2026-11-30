#include <atomic>
#include <fstream>
#include <mutex>
#include <queue>
#include <string>

#include "../Copy_Tool.h"

//
// Created by AbhishekJalkhare on 23-11-2026.
//
void write (Params& obj )
{
    // auto& [dstnPath, rbuffer ,fbuffer ,
    //     mtx, cv,  done_reading, stop_read] = obj;
    const std::string& dstnPath = obj.path;
    std::queue<Chunk>& rbuffer = obj.rbuffer;
    std::queue<Chunk>& fbuffer = obj.fbuffer;
    std::atomic<bool>& stop_read = obj.stop_read;
    bool& done_reading = obj.done_reading;
    std::mutex& mtx = obj.mtx;
    std::condition_variable& cv = obj.cv;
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
