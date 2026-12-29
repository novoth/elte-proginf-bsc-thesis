#pragma once

#include <glm/glm.hpp>
#include <vector>
#include <set>
#include <GL/glew.h>
#include <filesystem>

#include <stdio.h>
#include <string>
#include <iostream>
#include <fstream>
#include <SDL3_image/SDL_image.h>
#include <functional>
#include <cstdint>

#include <chrono>

typedef std::uint8_t marker_id;

class road;

struct vertex {
	glm::vec3 pos;
	glm::vec3 normal;
	glm::vec2 uv;
	float tex_id;
};

struct mesh {
	std::vector<vertex> vertices = {};
	std::vector<GLuint> indices = {};
	bool is_lines = false;
};

struct ogl_obj {
	GLuint vbo_id = 0;
	GLuint ibo_id = 0;
	GLuint vao_id = 0;
	GLsizei count = 0;
	bool is_lines = false;
};

struct img {
	std::vector<glm::u8vec4> pixel_data;
	unsigned int width = 0;
	unsigned int height = 0;

	void assign( const glm::uint32* pixels, unsigned int width, unsigned int height ) {
		this->width = width;
		this->height = height;

		const glm::u8vec4* _pixel_data = reinterpret_cast<const glm::u8vec4*>( pixels );
		pixel_data.assign( _pixel_data, _pixel_data + width * height );
	}

	const glm::u8vec4* data() const {
		return pixel_data.data();
	}
};

struct ray {
	glm::vec3 origin;
	glm::vec3 direction;
};

struct ray_intersection {
	float t;
	float u;
	float v;
};

struct marker_moved_arg {
	road* road_connection;
	marker_id id;
	glm::vec2 delta;

	marker_moved_arg( road* in_road_connection, const marker_id& in_id, const glm::vec2& in_delta ) : road_connection( in_road_connection ) {
		id = in_id;
		delta = in_delta;
	}
};

struct marker {
	explicit marker( road* in_road_connection = nullptr, glm::vec2* to_update = nullptr, std::function< void( marker_moved_arg ) > notify_function = nullptr ) : update_pos( to_update ), notify_on_update( std::move( notify_function ) ), road_connection( in_road_connection ) {
		notify_id = 0;

		if ( to_update ) {
			set_base_pos( *to_update, false );
		}
	}

	void set_base_pos( glm::vec2 new_value, bool call_notify_function = true ) {
		if ( !draggable ) {
			return;
		}
		if ( base_pos == new_value ) {
			return;
		}

		glm::vec2 delta = new_value - base_pos;
		base_pos = new_value;

		if ( update_pos ) {
			*update_pos = new_value;
		}
		if ( call_notify_function && notify_on_update ) {
			notify_on_update( marker_moved_arg( road_connection, get_id(), delta ) );
		}
	}

	void set_offset( glm::vec2 new_offset ) {
		offset = new_offset;
	}

	glm::vec2 get_offset() {
		return offset;
	}

	glm::vec2 get_ground_pos() {
		return base_pos + offset;
	}

	glm::vec2 get_base_pos() { return base_pos; }

	void set_id( marker_id new_notify_id ) {
		notify_id = new_notify_id;
	}

	marker_id get_id() {
		return notify_id;
	}
	
	road* get_road_connection() { return road_connection; }

	void lock() { draggable = false; }
	void unlock() { draggable = true; }
	bool get_lock_status() const { return draggable; }

	glm::vec3 multiply_color = glm::vec3( 1.f, 0.796f, 0.f );
private:
	road* road_connection;
	marker_id notify_id;

	glm::vec2 offset = glm::vec2( 0.f, 0.f );
	glm::vec2 base_pos = glm::vec2( 0.f, 0.f );
	glm::vec2 ground_pos = glm::vec2( 0.f, 0.f );
	glm::vec2 *update_pos = nullptr;
	bool draggable = true;

	std::function< void( marker_moved_arg ) > notify_on_update;
};

struct road_point {
	glm::vec2 pos;
	glm::vec2 forward;
	glm::vec2 right;
	float signed_curve_radius;
	float t_sample;
	bool allowed = true;
};

struct vec_pair {
	glm::vec2 start;
	glm::vec2 end;
	int id;

	vec_pair( int in_id, glm::vec2 in_a, glm::vec2 in_b ) {
		if ( in_a.x <= in_b.x ) {
			start = in_a;
			end = in_b;
		} else {
			start = in_b;
			end = in_a;
		}

		id = in_id;
	}
};

class axis_aligned_bounding_box {
	float x_min = 0;
	float x_max = 0;

	float y_min = 0;
	float y_max = 0;

	bool init = false;

	void swap_x() {
		if ( x_min > x_max ) {
			float tmp = x_min;
			x_min = x_max;
			x_max = tmp;
		}
	}

	void swap_y() {
		if ( y_min > y_max ) {
			float tmp = y_min;
			y_min = y_max;
			y_max = tmp;
		}
	}

public:
	axis_aligned_bounding_box() {
		init = false;
	}

	axis_aligned_bounding_box( const float& in_x_min, const float& in_y_min, const float& in_x_max, const float& in_y_max ) {
		reinit( in_x_min, in_y_min, in_x_max, in_y_max );
	}

	void reinit( const float& in_x_min, const float& in_y_min, const float& in_x_max, const float& in_y_max ) {
		x_min = in_x_min;
		x_max = in_x_max;
		y_min = in_y_min;
		y_max = in_y_max;

		swap_x();
		swap_y();

		init = true;
	}

	void set_x_min( float in_value ) {
		if ( !init ) { throw std::exception( "axis_aligned_bounding_box not yet initialized." ); }
		x_min = in_value;
		swap_x();
	}
	void set_x_max( float in_value ) {
		if ( !init ) { throw std::exception( "axis_aligned_bounding_box not yet initialized." ); }
		x_max = in_value;
		swap_x();
	}
	void set_y_min( float in_value ) {
		if ( !init ) { throw std::exception( "axis_aligned_bounding_box not yet initialized." ); }
		y_min = in_value;
		swap_y();
	}
	void set_y_max( float in_value ) {
		if ( !init ) { throw std::exception( "axis_aligned_bounding_box not yet initialized." ); }
		y_max = in_value;
		swap_y();
	}

	float get_x_min() { if ( !init ) { throw std::exception( "axis_aligned_bounding_box not yet initialized." ); } return x_min; }
	float get_x_max() { if ( !init ) { throw std::exception( "axis_aligned_bounding_box not yet initialized." ); } return x_max; }
	float get_y_min() { if ( !init ) { throw std::exception( "axis_aligned_bounding_box not yet initialized." ); } return y_min; }
	float get_y_max() { if ( !init ) { throw std::exception( "axis_aligned_bounding_box not yet initialized." ); }return y_max; }

	float get_size() { return ( x_max - x_min ) * ( y_max - y_min ); }

	void invalidate() {
		init = false;
	}

	void include( glm::vec2 point ) {
		if ( !init ) {
			reinit( point.x, point.y, point.x, point.y );
		} else {
			if ( point.x < x_min ) { set_x_min( point.x ); }
			if ( point.y < y_min ) { set_y_min( point.y ); }
			if ( point.x > x_max ) { set_x_max( point.x ); }
			if ( point.y > y_max ) { set_y_max( point.y ); }
		}
	}

	static bool do_overlap( const axis_aligned_bounding_box& a, const axis_aligned_bounding_box& b ) {
		return a.x_min <= b.x_max && a.x_max >= b.x_min && a.y_min <= b.y_max && a.y_max >= b.y_min;
	}

	bool is_included( const glm::vec2& point ) {
		return x_min <= point.x && x_max >= point.x && y_min <= point.y && y_max >= point.y;
	}

	bool is_y0_projection_included( const glm::vec3& point ) {
		return is_included( glm::vec2( point.x, point.z ) );
	}
	
	bool is_valid() { return init; }

	glm::vec2 x_min_y_min() { return glm::vec2( x_min, y_min ); }
	glm::vec2 x_min_y_max() { return glm::vec2( x_min, y_max ); }
	glm::vec2 x_max_y_min() { return glm::vec2( x_max, y_min ); }
	glm::vec2 x_max_y_max() { return glm::vec2( x_max, y_max ); }
};

#pragma region vec_pair comparator structs
struct sort_by_start {
	bool operator()( const vec_pair* a, const vec_pair* b ) const {
		if ( a->start.x != b->start.x ) {
			return a->start.x < b->start.x;
		}
		return a->id < b->id;
	}
};

struct sort_by_end {
	bool operator()( const vec_pair* a, const vec_pair* b ) const {
		if ( a->end.x != b->end.x ) {
			return a->end.x < b->end.x;
		}
		return a->id < b->id;
	}
};
#pragma endregion

#pragma region key modifiers
enum class modifier : unsigned char {
	none = 0,
	alt =	1 << 0,
	ctrl =	1 << 1,
	shift =	1 << 2,

	ctrl_alt = ctrl | alt,
	ctrl_shift = ctrl | shift,
	alt_shift = alt | shift,
	ctrl_alt_shift = ctrl | alt | shift,
};

constexpr modifier operator&( modifier a, modifier b );
constexpr modifier operator&( modifier a, modifier b );
constexpr modifier operator^( modifier a, modifier b );
constexpr modifier operator~( modifier a );
bool key_mod_used( modifier current_mod, modifier check );
void key_mod_set( modifier& current_mod, modifier to_set );
void key_mod_remove( modifier& current_mod, modifier to_remove );
void key_mod_toggle( modifier& current_mod, modifier to_remove );
#pragma endregion

GLuint attach_shader( const GLuint program_id, GLenum shader_type, const std::filesystem::path& file_name );
void link_program( const GLuint program_id );
ogl_obj create_obj_from_mesh( const mesh& in_mesh );
void clean_ogl_obj( ogl_obj& in_ogl_obj );
GLint uniform_location( const GLchar* uniform_name );
GLsizei mip_level_count( const img& in_img );
img load_img_from_file( const std::filesystem::path& file_name );
char orientation_char_from_camera_u( const float camera_u );
bool ray_hit_plane( const ray& in_ray, const glm::vec3 plane_point, const glm::vec3 plane_u, const glm::vec3 plane_v, ray_intersection& intersection );
bool ray_hit_ground_plane( const ray& in_ray, glm::vec2& position );
glm::vec2 bezier( const glm::vec2& a, const glm::vec2& b, const glm::vec2& c, const glm::vec2& d, const float t );
glm::vec2 bezier_1der( const glm::vec2& a, const glm::vec2& b, const glm::vec2& c, const glm::vec2& d, const float t );
glm::vec2 bezier_2der( const glm::vec2& a, const glm::vec2& b, const glm::vec2& c, const glm::vec2& d, const float t );
float get_bezier_signed_curve_radius( const glm::vec2& a, const glm::vec2& b, const glm::vec2& c, const glm::vec2& d, const float t );
float closest_bezier_param_to_point( const glm::vec2& a, const glm::vec2& b, const glm::vec2& c, const glm::vec2& d, const glm::vec2& p, glm::vec2* closest_pos );
float metric( const glm::vec2& a, const glm::vec2& b, const glm::vec2& c, const glm::vec2& d, const glm::vec2& p, const float& t );
glm::vec2 rot_right( const glm::vec2& v );
glm::vec2 lerp_vec2( const glm::vec2 point_a, const glm::vec2 point_b, const float t );
glm::vec2 s_mult( const float& s, const glm::vec2& v );
marker_id fill_marker_id( const unsigned int& segment_id, const unsigned int& point_id );
void read_marker_id( const marker_id& id, unsigned int& segment_id, unsigned int& point_id );
bool is_convex_triangle( const glm::vec2& prev, const glm::vec2& current, const glm::vec2& next );
template <typename T>
int safe_index_vector( const std::vector< T >& vector, int idx );
bool triangle_contains_point( const glm::vec2& a, const glm::vec2& b, const glm::vec2& c, const glm::vec2& point );
std::vector< GLuint > triangulate_road( const int& left_point_count, const int& offset = 0 );
glm::vec3 vec2_to_vec3_y0( const glm::vec2& vec );
std::vector< glm::vec2 > get_linestrip_self_intersections( const std::vector< glm::vec2 >& linestrip, const int& max = 10 );
std::vector< glm::vec2 > get_multi_linestrips_intersections( const std::vector< std::vector< glm::vec2 > >& combined_linestrips_list, const int& max = 10 );
glm::vec2 get_intersection_t_u_from( const vec_pair& a, const vec_pair& b );
float cross_2d( const glm::vec2& a, const glm::vec2& b );
std::string vec3_to_string( const glm::vec3& vec );
std::string vec2_to_string( const glm::vec2& vec );
float get_length_of_bezier_line( const glm::vec2& a, const glm::vec2& b, const glm::vec2& c, const glm::vec2& d, const float& t0, const float& t1, const int& m );