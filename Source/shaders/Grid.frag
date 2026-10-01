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

    uvec2 coord =  uvec2(st.x * float(W), st.y * float(H));

    vec2 chem = grid[0][coord.x][coord.y];

    float color = chem.x / (chem.y + chem.x);

    gl_FragColor = vec4(vec3(color), 1.0);

}
