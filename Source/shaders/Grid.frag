#pragma grid

layout (std430, binding = 4) buffer data
{
  readonly vec2 grid[2][W][H];
};

uniform sampler3D tex;

uniform uint u_PingPong;

in vec2 st;

void main()
{
    vec4 chem = texture(tex, vec3(st, 0));

    float color = chem.x / (chem.y + chem.x);

    gl_FragColor = vec4(vec3(color), 1.0);
    //gl_FragColor = vec4(st, 0.0, 1.0);

}
