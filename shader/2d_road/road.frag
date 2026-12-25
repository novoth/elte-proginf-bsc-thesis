#version 430

uniform sampler2D used_tex;
uniform float tex_scale;

out vec4 final_color;

in vec2 tex_coords;
in vec3 normal;
in float tex_id;

void main() {
	if ( tex_id < -9 ) {
		discard;
	}

	float TEX_SIZE = 4.0;
	float TEX_SCALE = tex_scale;

	float used_tex_id = min( 15.0, tex_id );
	vec2 used_tex_coords = tex_coords / TEX_SCALE;
	
	float x = mod( used_tex_id, TEX_SIZE );
	float y = floor( used_tex_id / TEX_SIZE );

	vec2 base_uv = vec2( x, y );

	float x_rem = used_tex_coords.x - floor( used_tex_coords.x );
	float y_rem = used_tex_coords.y - floor( used_tex_coords.y );

	final_color = vec4( normal, 1.0 );
	
	if ( used_tex_id >= 0.0 ) {
		final_color = texture( used_tex, vec2( base_uv.x + x_rem, base_uv.y + y_rem ) / TEX_SIZE );
	}
}