#version 430

uniform sampler2D test_texture;
uniform int state;

out vec4 final_color;

in vec2 tex_coords;
in vec2 original_uv;
in vec3 debug_color;

void main() {
	float TEXTURE_SIZE = 2.0;
	float x_remainder = tex_coords.x - floor( tex_coords.x );
	float y_remainder = tex_coords.y - floor( tex_coords.y );

	final_color = vec4( debug_color, 1.0 );

	if ( original_uv.x > -0.5 ) {
		final_color = texture( test_texture, vec2( original_uv.x + x_remainder, original_uv.y + y_remainder ) / TEXTURE_SIZE );
	} else {
		if ( debug_color.r < 0.001 && debug_color.g < 0.001 && debug_color.b < 0.001 ) {
			discard;
		}
	}
}