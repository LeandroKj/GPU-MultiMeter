#pragma once

#ifndef LOG2_GPU_BUFFER_SIZE
#define LOG2_GPU_BUFFER_SIZE (10u)
#endif

#ifndef GPU_BUFFER_SIZE
#define GPU_BUFFER_SIZE ( 1u << LOG2_GPU_BUFFER_SIZE)
#endif

#ifndef GPU_BUFFER_SIZE_BYTES
#define GPU_BUFFER_SIZE_BYTES ((unsigned int)sizeof(float) * GPU_BUFFER_SIZE)
#endif