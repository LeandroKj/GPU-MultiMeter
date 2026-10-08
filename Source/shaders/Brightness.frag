#pragma buffersize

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
    gl_FragColor = vec4(0.0, feats[3], 0.0, 1.0);
}
