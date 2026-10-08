#pragma once

#include <JuceHeader.h>

#include "Utilities.h"

#include <fstream>
#include <sstream>
#include <string>

namespace ShaderPreprocessor
{
	static std::string parseShader(const std::string filepath)
    {
        std::ifstream stream(SHADER_PATH + filepath);

        std::string line;
        std::stringstream ss;

        ss << "#version 430 compatibility" << std::endl;

        while (std::getline(stream, line))
        {

            if (line == "#pragma MultiMeter")
            {
                ss << "#define LOG2_GPU_BUFFER_SIZE " + String(LOG2_GPU_BUFFER_SIZE) << "\n";
                ss << "#define GPU_BUFFER_SIZE " + String(GPU_BUFFER_SIZE) << "\n";
                ss << "#define GPU_WARP " + String(GPU_WARP) << "\n";
            }
            else if (line == "#pragma grid")
            {
                ss << "#define W " + String(GRID_WIDTH) << "\n";
                ss << "#define H " + String(GRID_HEIGHT) << "\n";

            }
            else if (line == "#pragma PI")
            {
                ss << "#define PI 3.141592653589793115997963468544185161590576171875" << "\n";
            }
            else {
                ss << line << "\n";
            }
        }

        return ss.str();
    }
};
