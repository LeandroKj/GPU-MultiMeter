#version 430 core

#pragma grid

uniform mat3 u_NormalizationMatrix;

layout (std430, binding = 4) buffer data
{
  readonly vec2 grid[2][W][H];
};

uniform uint u_PingPong;

void main()
{
    vec2 st = (u_NormalizationMatrix * vec3(gl_FragCoord.x, gl_FragCoord.y, 1.0)).xy;

    uvec2 coord =  uvec2(st.x * 2 * W, st.y * H);
    uint ch = coord.x / W;
    coord.x %= W; 
    gl_FragColor = vec4(grid[ch][coord.x][coord.y], 0.0, 1.0);

}
