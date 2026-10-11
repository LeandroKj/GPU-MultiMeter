#pragma grid

uniform sampler3D tex;

uniform uint u_PingPong;

in vec2 st;

void main()
{
    vec4 chem = texture(tex, vec3(st, 0));

    float color = chem.x / (chem.y + chem.x);

    gl_FragColor = vec4(vec3(color), 1.0);
    //gl_FragColor = vec4(0.3, 0.7, 0.0, 1.0);

}
