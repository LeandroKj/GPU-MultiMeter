#version 430 core
#define GPU_BUFFER_SIZE 512

uniform float u_Time;
uniform mat3 u_NormalizationMatrix;

layout (std430, binding = 0) buffer audio
{
  float buffers[][GPU_BUFFER_SIZE];
};

layout (std430, binding = 1) buffer features
{
  readonly float feats[];
};

void main()
{
    vec2 st = (u_NormalizationMatrix * vec3(gl_FragCoord.x, gl_FragCoord.y, 1.0)).xy;

    gl_FragColor = vec4(0.0, feats[3], 0.0, 1.0);

}
