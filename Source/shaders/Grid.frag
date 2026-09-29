#version 430 core

#pragma grid

uniform mat3 u_NormalizationMatrix;

layout (std430, binding = 4) buffer data
{
  readonly float grid[2][W][H];
};

uniform uint u_PingPong;

void main()
{
    vec2 st = (u_NormalizationMatrix * vec3(gl_FragCoord.x, gl_FragCoord.y, 1.0)).xy;

    uvec2 coord =  uvec2(floor(st * 5));
    gl_FragColor = vec4(vec3(grid[u_PingPong][coord.x][coord.y]), 1.0);

}
