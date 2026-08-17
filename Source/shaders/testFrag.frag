#version 430 core

layout(std430, binding = 0) buffer inColor
{
    float color[];
};

out vec4 FragColor;

void main()
{

    FragColor = vec4(color[0], color[1], color[2], 1.0);
}