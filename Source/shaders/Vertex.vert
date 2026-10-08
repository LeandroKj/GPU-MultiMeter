out vec2 st;

void main() 
{
    gl_Position = gl_Vertex;
    st = gl_MultiTexCoord0.xy;
}

