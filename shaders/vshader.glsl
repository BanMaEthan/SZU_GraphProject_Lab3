#version 330 core

struct Light{
    vec4 ambient;
    vec4 diffuse;
    vec4 specular;
    vec3 position;
};

struct Material{
    vec4 ambient;
    vec4 diffuse;
    vec4 specular;
    float shininess;
};

in vec3 vPosition;
in vec3 vColor;
in vec3 vNormal;

out vec4 color;
out vec3 norm;
out vec3 pos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat4 objectModelMatrix;

uniform vec3 eye_position;
uniform Light light;
uniform Material material;
uniform int ambientOpen;
uniform int DiffuseOpen;
uniform int SpecularOpen;

uniform bool enableClip;
uniform vec4 clipPlane;

void main()
{
    vec4 worldPos = model * vec4(vPosition, 1.0);
    gl_Position = projection * view * worldPos;

    if (enableClip) {
        vec4 trueWorldPos = objectModelMatrix * vec4(vPosition, 1.0);
        gl_ClipDistance[0] = dot(trueWorldPos, clipPlane);
    }

    mat4 ModelView = view * model;
    vec3 pos_cam = (ModelView * vec4(vPosition, 1.0)).xyz;
    vec3 l_pos = (view * vec4(light.position, 1.0)).xyz;
    vec3 norm_cam = (ModelView * vec4(vNormal, 0.0)).xyz;

    vec3 N = normalize(norm_cam);
    vec3 V = normalize(-pos_cam);
    vec3 L = normalize(l_pos - pos_cam);
    vec3 R = reflect(-L, N);

    vec4 I_a = light.ambient * material.ambient;
    float diffuse_dot = max(dot(L, N), 0.0);
    vec4 I_d = diffuse_dot * light.diffuse * material.diffuse;
    float specular_dot_pow = pow(max(dot(R, V), 0.0), material.shininess);
    vec4 I_s = specular_dot_pow * light.specular * material.specular;
    if (dot(L, N) < 0.0) {
        I_s = vec4(0.0, 0.0, 0.0, 1.0);
    }
    color = (ambientOpen != 0 ? I_a : vec4(0.0))
          + (DiffuseOpen != 0 ? I_d : vec4(0.0))
          + (SpecularOpen != 0 ? I_s : vec4(0.0));
    color.a = 1.0;
}