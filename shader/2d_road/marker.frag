#version 430 core

uniform sampler2D used_texture;
uniform float highlight_amount;
uniform vec3 mult_color;

in vec2 tex_coords;

out vec4 final_color;

void main() {
	final_color = texture( used_texture, tex_coords );
	
	final_color.r *= mult_color.r;
	final_color.g *= mult_color.g;
	final_color.b *= mult_color.b;
	
	if ( final_color.a < 0.5 ) {
		discard;
	}

	final_color += vec4( highlight_amount, highlight_amount, highlight_amount, 1.0 );
	final_color.r = min( 1.0, final_color.r );
	final_color.g = min( 1.0, final_color.g );
	final_color.b = min( 1.0, final_color.b );
}