#pragma once

#include <JuceHeader.h>

#include <fstream>
#include <sstream>

enum SSBOName
{
    audio,
    features,
    twiddles,
    fftaux
};

class ShaderPreprocessor
{
public:

    static constexpr unsigned int GPU_WARP = 32u; //Assunzione valida per la maggior parte delle GPU moderne
    static constexpr double PI = 3.141592653589793115997963468544185161590576171875;

    ShaderPreprocessor();
    ~ShaderPreprocessor();

    enum DirectiveType
    {
        define,
        uniformf
    };

    void setShaderDirectory(File dir);
    void setShaderDirectory(String absoluteDirPath);

    void setLog2ofBufferSize(unsigned int log2);

    void setBaseColor(Colour color);

    void addDirective(const String& keyword, DirectiveType type, const String& name, var value);
    void addSSBODeclaration(SSBOName id, const String& keyword, const String& layout);

    static std::string getVertexSource();

    std::string readAndParseShader(const std::string& filepath);

    std::string parseShader(const std::string& source);

private:

    //Macro native
    unsigned int LOG2_GPU_BUFFER_SIZE;
    std::string baseColorDirective;

    std::unordered_map<String, Array<String>> macros;

    struct SSBODeclaration
    {
        SSBOName type;
        std::string layout;
    };

    std::unordered_map<std::string, SSBODeclaration> ssboMap;
    
    std::string parseShaderStream(std::istream& stream);

    void processLine(const std::string& line, std::stringstream& ss);

    File shaderPath;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ShaderPreprocessor);

};
