#pragma once

//GLCall\((.+?)\);

#ifndef LOG2_GPU_BUFFER_SIZE
#define LOG2_GPU_BUFFER_SIZE (9u)
#endif

#ifndef GPU_BUFFER_SIZE
#define GPU_BUFFER_SIZE ( 1 << LOG2_GPU_BUFFER_SIZE)
#endif

#ifndef GPU_BUFFER_SIZE_BYTES
#define GPU_BUFFER_SIZE_BYTES ((unsigned int)sizeof(float) * GPU_BUFFER_SIZE)
#endif

#ifndef GPU_NUM_WORKGROUPS
#define GPU_NUM_WORKGROUPS (GPU_BUFFER_SIZE / 32u)
#endif