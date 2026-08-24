#version 430 core

uniform float u_Time;
uniform mat3 u_NormalizationMatrix;

layout (binding = 1) buffer features
{
  float extractedFeatures[];
};

void main()
{
    vec2 st = (u_NormalizationMatrix * vec3(gl_FragCoord.x, gl_FragCoord.y, 1.0)).xy;

    float color = extractedFeatures[0];///10000.0;

    gl_FragColor = vec4(color, 0.0, 0.0, 1.0);

}

