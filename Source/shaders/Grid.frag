#version 430 core

uniform mat3 u_NormalizationMatrix;

layout (std430, binding = 4) buffer data
{
  readonly float grid[5][5];
};

void main()
{
    vec2 st = (u_NormalizationMatrix * vec3(gl_FragCoord.x, gl_FragCoord.y, 1.0)).xy;

    uvec2 coord =  uvec2(floor(st * 5));
    gl_FragColor = vec4(vec3(grid[coord.x][coord.y]), 1.0);

}
