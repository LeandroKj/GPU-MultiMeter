#pragma once

#ifndef LOG2_GPU_BUFFER_SIZE
#define LOG2_GPU_BUFFER_SIZE (10u)
#endif

#ifndef GPU_BUFFER_SIZE
#define GPU_BUFFER_SIZE ( 1 << LOG2_GPU_BUFFER_SIZE)
#endif

//GLCall\((.+?)\);

//Idea: il DSP viene forzato a ogni buffer che arriva dall'host ma le grafiche vengono 