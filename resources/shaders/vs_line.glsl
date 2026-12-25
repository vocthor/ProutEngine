#version 410 core

layout (location = 0) in vec3 in_position;
layout (location = 1) in vec4 in_color;

layout(std140) uniform CameraUBO {
    mat4 view;
    mat4 projection;
    vec4 viewPos;
} camera;


layout(location = 0) out vec4 out_color;

/***********************************************/

void main()
{
    vec4 view_position = camera.view * vec4(in_position, 1.0);
    view_position.xyz *= 0.999; // z-fighting : les lignes sont toujours devant le reste
    gl_Position = camera.projection * view_position;
    
    out_color = in_color;
}