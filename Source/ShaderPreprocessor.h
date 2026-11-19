#pragma once

#include <JuceHeader.h>

#include "Utilities.h"
#include "FragmentShadersSource.h"
#include "PluginParameters.h"

#include <fstream>
#include <sstream>
#include <string>
#include <regex>

enum SSBOName
{
    audio,
    features,
    twiddles,
    fftaux
};

static struct SSBODeclaration
{
    SSBOName type;
    std::string layout;
};

static std::map<std::string, SSBODeclaration> ssboMap =
{ 
    { "audio",{ audio, "float buffers[][2][GPU_BUFFER_SIZE]"}},
    { "features",{ features, "vec2 feats[]"}},
    { "twiddles", { twiddles, "dvec2 twidds[]"}},
    { "fftaux",{ fftaux, "dvec2 fftAuxBuffer[2][2][GPU_BUFFER_SIZE]"}}
};

static void processLine(const std::string& line, std::stringstream& ss)
{
    std::stringstream words(line);

    std::string word;

    if (!(words >> word)) { return; }

    if (word != "#pragma")
    {
        ss << line << std::endl;
        return;
    }

    if (!(words >> word)) { return; }

    if (word == "buffersize")
    {
        ss << "#define LOG2_GPU_BUFFER_SIZE " + String(LOG2_GPU_BUFFER_SIZE) << std::endl;
        ss << "#define GPU_BUFFER_SIZE " + String(GPU_BUFFER_SIZE) << std::endl;
        ss << "#define GPU_WARP " + String(GPU_WARP) << std::endl;
    }
    else if (word == "ffthistory")
    {
        ss << "#define MAX_FFT_HISTORY_STORED_BUFFERS " + String(MAX_FFT_HISTORY_STORED_BUFFERS) << std::endl;
    }
    else if (word == "grid")
    {
        ss << "#define W " + String(GRID_WIDTH) << std::endl;
        ss << "#define H " + String(GRID_HEIGHT) << std::endl;

    }
    else if (word == "rdparamnames")
    {
        ss << "uniform float " << Parameters::nameRDK << " = " << Parameters::defaultRDK << ";" << std::endl;
        ss << "uniform float " << Parameters::nameRDF << " = " << Parameters::defaultRDF << ";" << std::endl;
        ss << "uniform float " << Parameters::nameRDSpeed << " = " << Parameters::defaultRDSpeed << ";" << std::endl;

    }
    else if (word == "basecolor")
    {
        String color =      String(BASECOLOR.getFloatRed())
                    + "," + String(BASECOLOR.getFloatGreen()) 
                    + "," + String(BASECOLOR.getFloatBlue());
        ss << "uniform vec3 u_BaseColor = vec3(" << color << ");" << std::endl;

    }
    else if (word == "PI")
    {
        ss << "#define PI " << String(PI) << std::endl;
        ss << "#define INV_PI " << String(1.0 / PI) << std::endl;
    }
    else if (word == "worksize")
    {
        ss << "layout(";

        for (char dimension = 'x'; dimension <= 'z' && (words >> word); dimension++)
        {
            if (dimension != 'x') { ss << ','; }
            ss << "local_size_" << dimension << " = " << word;
        }

        ss << ") in;" << std::endl;
    }
    else if (word == "ssbo")
    {
        if (words >> word)
        {
            if (ssboMap.find(word) != ssboMap.end()) {
                ss << "layout(std430, binding = " << String(ssboMap[word].type) << ") buffer " << word << " {" << std::endl;

                std::string access;
                if (!(words >> access) || access != "write") { ss << "readonly "; }

                ss << ssboMap[word].layout << "; };" << std::endl;
            }
        }
    }
}

static std::string parseShaderStream(std::istream& stream)
{
    std::string line;
    std::stringstream ss;

    ss << "#version 430 compatibility" << std::endl;

    while (std::getline(stream, line))
    {
        processLine(line, ss);
    }

    return ss.str();
}

namespace ShaderPreprocessor
{

    static std::string getVertexSource()
    {
        return R"(
                out vec2 st;

                void main() 
                {
                    gl_Position = gl_Vertex;
                    st = gl_MultiTexCoord0.xy;
                }
            )";
    }

    static std::string readAndParseShader(const std::string& filepath)
    {
        std::ifstream file = std::ifstream(FragmentSource::fragmentShadersDirectory.getChildFile(filepath).getFullPathName().toStdString());
        if (file.is_open())
        {
            auto s = parseShaderStream(file);
            file.close();
            return s;
        }

        return "";

    }

    static std::string parseShader(const std::string& source)
    {
        return parseShaderStream(std::stringstream(source));
    }

};
