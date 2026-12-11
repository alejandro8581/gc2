#version 120

uniform sampler2D u_Texture;
uniform int u_TextureEnabled;
uniform int u_Shading;
uniform float u_Ambient;
uniform vec3 u_LightPos[3];
uniform int u_LightEnabled[3];
uniform float u_LightIntensity[3];
uniform vec3 u_MaterialAmbient;
uniform vec3 u_MaterialDiffuse;
uniform vec3 u_MaterialSpecular;
uniform float u_MaterialShininess;

varying vec4 v_Color;
varying vec3 v_Position;
varying vec3 v_Normal;
varying vec2 v_UV;

void main()
{
    vec4 baseColor = v_Color;
    if (u_TextureEnabled != 0)
        baseColor *= texture2D(u_Texture, v_UV);

    if (u_Shading == 2)
    {
        vec3 N = normalize(v_Normal);
        vec3 V = normalize(-v_Position);
        vec3 result = u_MaterialAmbient * u_Ambient;
        for (int i = 0; i < 3; i++)
        {
            if (u_LightEnabled[i] != 0)
            {
                vec3 L = normalize(u_LightPos[i] - v_Position);
                vec3 R = reflect(-L, N);
                float diffuse = max(dot(N, L), 0.0);
                float specular = pow(max(dot(R, V), 0.0), u_MaterialShininess);
                result += u_MaterialDiffuse * diffuse * u_LightIntensity[i];
                result += u_MaterialSpecular * specular * u_LightIntensity[i];
            }
        }
        gl_FragColor = vec4(result, 1.0) * baseColor;
    }
    else
    {
        gl_FragColor = baseColor;
    }
}
