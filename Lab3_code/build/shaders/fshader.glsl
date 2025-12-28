#version 330 core

in vec4 color;
out vec4 fColor;

uniform int isShadow;
uniform float shadowAlpha;

void main()
{
    if (isShadow == 1) {
        fColor = vec4(0.0, 0.0, 0.0, shadowAlpha);
    } else {
        fColor = color;
    }
}