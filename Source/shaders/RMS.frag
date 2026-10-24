#pragma ssbo features

in vec2 st;

void main()
{
    uint ch = uint(st.x > 0.5);
    vec2 rmsNormDB = 1.0 + 20.0 / 90.0 * (log(feats[0])/log(10));
    float brightness = 1.0;
    float color = step(st.y, rmsNormDB[ch]) * brightness;

    gl_FragColor = vec4(0.0, color, 0.0, 1.0);
    //gl_FragColor = vec4(st, 0.0, 1.0);

}

