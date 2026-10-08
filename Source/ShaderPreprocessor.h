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
            std::stringstream words(line);

            std::string word;

            if (!(words >> word)) { continue; }

            if (word != "#pragma")
            {
                ss << line << std::endl;
                continue;
            }

            if (!(words >> word)) { continue; }

            if (word == "buffersize")
            {
                ss << "#define LOG2_GPU_BUFFER_SIZE " + String(LOG2_GPU_BUFFER_SIZE) << std::endl;
                ss << "#define GPU_BUFFER_SIZE " + String(GPU_BUFFER_SIZE) << std::endl;
                ss << "#define GPU_WARP " + String(GPU_WARP) << std::endl;
            }
            else if (word == "grid")
            {
                ss << "#define W " + String(GRID_WIDTH) << std::endl;
                ss << "#define H " + String(GRID_HEIGHT) << std::endl;

            }
            else if (word == "PI")
            {
                ss << "#define PI 3.141592653589793115997963468544185161590576171875" << std::endl;
            }
            else if (word == "worksize")
            {
                ss << "layout(";

                for (char dimension = 'x'; dimension <= 'z' && (words >> word); dimension++)
            {
                    if (dimension != 'x') { ss << ','; }
                    ss << "local_size_" << dimension << " = " << word;
            }

                ss << ") in;";
            }
        }

        return ss.str();
    }
};
