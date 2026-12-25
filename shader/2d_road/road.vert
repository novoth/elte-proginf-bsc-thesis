#version 430 core

layout( location = 0 ) in vec3 vbo_obj_space_pos;
layout( location = 1 ) in vec3 vbo_obj_space_normal;
layout( location = 2 ) in vec2 vbo_tex_coords;
layout( location = 3 ) in float vbo_tex_id;

out vec2 tex_coords;
out vec3 normal;
out float tex_id;

uniform mat4 view_proj;
uniform mat4 world;
uniform mat4 world_i_t;

void main() {
	gl_Position = view_proj * world * vec4( vbo_obj_space_pos, 1 );
	tex_coords = vbo_tex_coords;
	tex_id = float( vbo_tex_id );
	normal = vbo_obj_space_normal;
}