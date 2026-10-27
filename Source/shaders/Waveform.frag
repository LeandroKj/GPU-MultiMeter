#pragma buffersize
#pragma ssbo audio
#pragma ssbo twiddles

float drawSample(float value, vec2 context)
{
    return (smoothstep(value - 0.0001, value, context.y) - smoothstep(value, 0.0001 + value, context.y));
}

in vec2 st;

void main()
{
    uint x =  uint(floor(st.x * GPU_BUFFER_SIZE));
    uint ch = uint(st.y > 0.5);
    float value = (buffers[0][ch][x] * 0.25) + 0.25 + ch * 0.5;
    float color = smoothstep(value - 0.006, value, st.y) - smoothstep(value, 0.006 + value, st.y);//drawSample(samples.x, vec2(st.x, (st.y - 0.5) * 2.0)) + drawSample(samples.y, st * vec2(1.0, 2.0));

    //float twid = (float(twidds[x][1]) + 1) * 0.5;
    //twid = smoothstep(twid - 0.006, twid, st.y) - smoothstep(twid, 0.006 + twid, st.y);

    gl_FragColor = vec4(vec3(color), 1.0);//float(color > 0.0));
    //gl_FragColor = vec4(st, 0.0, 1.0);

}
