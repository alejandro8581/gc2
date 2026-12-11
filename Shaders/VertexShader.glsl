#version 120

attribute vec4 a_Position;
attribute vec3 a_Normal;
attribute vec2 a_UV;

uniform mat4 u_ProjectionMatrix;
uniform mat4 u_MVMatrix;
uniform mat4 u_VMatrix;
uniform vec4 u_Color;
uniform int u_Luz0;
uniform int u_Shading;
uniform float u_Ambient;

varying vec4 v_Color;
varying vec3 v_Position;
varying vec3 v_Normal;
varying vec2 v_UV;

void main()
{
    vec3 P = vec3(u_MVMatrix * a_Position);
    vec3 N = normalize(mat3(u_MVMatrix) * a_Normal);
    vec3 shadeNormal = (u_Shading == 0) ? normalize(vec3(0.577, 0.577, 0.577)) : N;
    vec3 L = normalize(vec3(u_VMatrix * vec4(-100.0, 100.0, 50.0, 1.0)) - P);
    float diffuse = max(dot(shadeNormal, L), 0.0);
    float factor = u_Ambient + (u_Luz0 != 0 ? diffuse : 0.0);

    v_Position = P;
    v_Normal = N;
    v_UV = a_UV;
    v_Color = u_Color * factor;
    gl_Position = u_ProjectionMatrix * vec4(P, 1.0);
}
