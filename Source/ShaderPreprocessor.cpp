#include "ShaderPreprocessor.h"

JUCE_IMPLEMENT_SINGLETON(ShaderPreprocessor);

ShaderPreprocessor::ShaderPreprocessor()
{
    addSSBODeclaration(audio, "audio", "float buffers[][2][GPU_BUFFER_SIZE]");
    addSSBODeclaration(features, "features", "vec2 feats[]");
    addSSBODeclaration(twiddles, "twiddles", "dvec2 twidds[]");
    addSSBODeclaration(fftaux, "fftaux", "dvec2 fftAuxBuffer[2][2][GPU_BUFFER_SIZE]");

    addDirective("PI", define, "PI", PI);
    addDirective("PI", define, "INV_PI", 1.0 / PI);
}

ShaderPreprocessor::~ShaderPreprocessor()
{
    clearSingletonInstance();
}

std::string ShaderPreprocessor::readAndParseShader(const std::string& filepath)
{
    std::ifstream file = std::ifstream(shaderPath.getChildFile(filepath).getFullPathName().toStdString());
    if (!file.is_open()) { jassertfalse; return ""; }

    auto s = parseShaderStream(file);
    file.close();
    return s;

}

void ShaderPreprocessor::setShaderDirectory(File dir)
{
    shaderPath = dir;

}

void ShaderPreprocessor::setShaderDirectory(String absoluteDirPath)
{
    shaderPath = File(absoluteDirPath);
}

void ShaderPreprocessor::setLog2ofBufferSize(unsigned int log2)
{
    LOG2_GPU_BUFFER_SIZE = log2;

    macros["buffersize"].clear();

    addDirective("buffersize", define, "LOG2_GPU_BUFFER_SIZE", (int)LOG2_GPU_BUFFER_SIZE);
    addDirective("buffersize", define, "GPU_BUFFER_SIZE", (int)(1u << LOG2_GPU_BUFFER_SIZE));

}

void ShaderPreprocessor::setBaseColor(Colour color)
{
    String c = String(color.getFloatRed())
        + "," + String(color.getFloatGreen())
        + "," + String(color.getFloatBlue());
    baseColorDirective = "uniform vec3 u_BaseColor = vec3(" + c.toStdString() + ");\n";
}

void ShaderPreprocessor::addDirective(const String& keyword, DirectiveType type, const String& name, var value)
{
    String dirStr;

    String val = value.toString();

    switch (type)
    {
    case define:
        dirStr << String("#define ") + name + " " + val + "\n";
        break;

    case uniformf:
        dirStr << "uniform float " + name + " = " + val + ";" + "\n";
        break;
    }

    macros[keyword].addIfNotAlreadyThere(dirStr);

}

void ShaderPreprocessor::addSSBODeclaration(SSBOName id, const String& keyword, const String& layout)
{
    jassert(ssboMap.find(keyword.toStdString()) == ssboMap.end());
    ssboMap[keyword.toStdString()] = {id, layout.toStdString()};

}

std::string ShaderPreprocessor::getVertexSource()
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

std::string ShaderPreprocessor::parseShader(const std::string& source)
{
    return parseShaderStream(std::stringstream(source));
}

std::string ShaderPreprocessor::parseShaderStream(std::istream& stream)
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

void ShaderPreprocessor::processLine(const std::string& line, std::stringstream& ss)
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

    for (auto& [keyword, macro] : macros)
    {
        if (keyword == String(word))
        {
            for (auto& directive : macro)
            {
                ss << directive;
            }

            return;
        }
    }

    //if (word == "buffersize")
    //{
    //    ss << "#define LOG2_GPU_BUFFER_SIZE " + String(LOG2_GPU_BUFFER_SIZE) << std::endl;
    //    ss << "#define GPU_BUFFER_SIZE " + String(1u << LOG2_GPU_BUFFER_SIZE) << std::endl;
    //    ss << "#define GPU_WARP " + String(GPU_WARP) << std::endl;
    //}
    //else if (word == "ffthistory")
    //{
    //    ss << "#define MAX_FFT_HISTORY_STORED_BUFFERS " + String(MAX_FFT_HISTORY_STORED_BUFFERS) << std::endl;
    //}
    //else if (word == "grid")
    //{
    //    ss << "#define W " + String(GRID_WIDTH) << std::endl;
    //    ss << "#define H " + String(GRID_HEIGHT) << std::endl;

    //}
    //else if (word == "rdparamnames")
    //{
    //    ss << "uniform float " << Parameters::nameRDK << " = " << Parameters::defaultRDK << ";" << std::endl;
    //    ss << "uniform float " << Parameters::nameRDF << " = " << Parameters::defaultRDF << ";" << std::endl;
    //    ss << "uniform float " << Parameters::nameRDSpeed << " = " << Parameters::defaultRDSpeed << ";" << std::endl;

    //}

    //Direttive speciali
    if (word == "basecolor")
    {
        ss << baseColorDirective;

    }
    //else if (word == "PI")
    //{
    //    ss << "#define PI " << String(PI) << std::endl;
    //    ss << "#define INV_PI " << String(1.0 / PI) << std::endl;
    //}
    else if (word == "worksize")
    {
        ss << "layout(";

        for (char dimension = 'x'; dimension <= 'z' && (words >> word); dimension++)
        {
            if (dimension != 'x') { ss << ','; }

            if (word == "GPU_WARP")
            {
                word = String(GPU_WARP).toStdString();
            }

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
