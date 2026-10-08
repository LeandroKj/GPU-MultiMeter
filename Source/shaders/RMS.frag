layout (std430, binding = 1) buffer features
{
  vec2 feats[];
};

in vec2 st;

void main()
{
    uint ch = uint(st.x > 0.5);
    vec2 rmsNormDB = 1.0 + 20.0 / 90.0 * (log(feats[4])/log(10));
    float brightness = 1.0;//feats[1][ch] / feats[0][ch];
    float color = step(st.y, rmsNormDB[ch]) * brightness;

    gl_FragColor = vec4(color, 0.0, 0.0, 1.0);

}

