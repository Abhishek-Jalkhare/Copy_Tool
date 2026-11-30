//
// Created by AbhishekJalkhare on 25-11-2026.
//
#include <exception>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

#include "../Copy_Tool.h"

void storeError (std::mutex& mtx , std::exception_ptr& error , const std::exception_ptr& e)
{
    std::lock_guard<std::mutex> lock(mtx);
    if (!error) error = e;
}

void copy_file(const parser_params& params)
{
    SharedState state;
    const size_t kBuffers = params.buffers;
    for (size_t i = 0; i < kBuffers; ++i)
    {
        state.fbuffer.push(Chunk{ std::vector<char>(params.chunk_size), 0 });
    }

    std::exception_ptr e;
    std::jthread t1([&]()
    {
        try
        {
            read(params.srcPath ,state);
        }catch (...)
        {
            storeError(state.mtx,e,std::current_exception());
        }
    });

    std::jthread t2([&]()
    {
        try
        {
            write(params.dstPath,state);
        }catch (...)
        {
            storeError(state.mtx,e,std::current_exception());
        }
    });

    t1.join();
    t2.join();

    if (e) rethrow_exception(e);
}