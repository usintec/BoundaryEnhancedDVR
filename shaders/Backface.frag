#version 430 core

in vec3 TexCoord;

out vec4 FragColor;

void main()
{
    // store the proxy-geometry texture coordinate in RGB
    FragColor=vec4(TexCoord,1.);
}
