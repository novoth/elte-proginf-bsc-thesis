#pragma once

#include <glm/glm.hpp>
#include <stdexcept>
#include <cstdlib>

#include "util/u_ogl.h"

enum lane_type { ROAD, PAVEMENT, BIKE, GRASS };

static const char* const lane_type_strings[] = {
	"Asphalt",
	"Pavement",
	"Bike path",
	"Grass",
};

struct lane {
	std::string name;
	lane_type type;
	float width;
	bool raised;

	lane() {
		std::stringstream ss;
		ss << "lane #" << rand() % 9000 + 1000;
		name = ss.str().c_str();
		type = ROAD;
		width = 3.f;
		raised = false;
	}

	lane( const std::string& in_name, const lane_type& in_type, const float& in_width, const bool& in_raised ) : name( in_name ), type( in_type ), width( in_width ), raised( in_raised ) {}
};

struct bezier_segment {
	bezier_segment( glm::vec2 start_handle, glm::vec2 end_handle, glm::vec2 end_point ) {
		this->start_handle = start_handle;
		this->end_handle = end_handle;
		this->end_point = end_point;
	}

	glm::vec2 start_handle; // start: previous segment end
	glm::vec2 end_handle;
	glm::vec2 end_point;
};

struct road_exp {
	mesh road_mesh;
	std::vector< marker > markers;
	mesh outline_mesh;
	
	ogl_obj outline_gpu;
	ogl_obj road_gpu;

	std::vector< glm::vec2 > outline_circular_linestrip;
	
	bool valid = false;
};

class road
{
public:
	road( int in_id );
	~road();

	glm::vec2 sample_bezier_segment( const int segment_id, const float t );
	float sample_curvature_auto_segment( const float t );
	glm::vec2 sample_bezier_auto_segment( const float t );
	glm::vec2 sample_bezier_derivative_auto( const int& derivative, const float& t );
	std::vector<marker> get_road_markers();

	void set_start_position( const glm::vec2& pos );

	int segment_count() const { return ( int )bezier_segments.size(); };

	int get_id() const { return id; }

	float get_width() const;

	mesh generate_road_mesh( const float& d_t );

	bool get_force_marker_status() const { return force_markers_shown; }
	bool get_lock_window_status() const { return lock_edit_window_open; }

	void set_force_marker_status( bool new_status ) {
		force_markers_shown = new_status;
		if ( force_markers_shown ) {
			lock_edit_window_open = true;
		}
	}
	void set_lock_window_status( bool new_status ) {
		lock_edit_window_open = new_status;
		if ( !lock_edit_window_open ) {
			force_markers_shown = false;
		}
	}

	std::vector< lane > lanes = {};

	road_exp road_export;

	void extend_segment( bool from_front = false );
	void remove_segment( bool from_front = false );

	void regenerate_markers();
	void regenerate_road( const float& resolution = 0.01f );
	void regenerate_local_merged_lanes();

	int get_offset_setting_option_count() const { return 2 * static_cast< int >( lanes.size() ); }
	void offset_setting_changed();

	float get_closest_parameter_to_road( const glm::vec2& p, glm::vec2* ret );
	float get_road_length_with_right_offset( const float& from_t, const float& to_t, const float& right_offset );
	bool is_point_in_road( const glm::vec2& p );

	std::function< void() > deselect_marker_callback = nullptr;

	void split_at_param( const float& t );
	void merge_at_marker( marker& in_marker );

	axis_aligned_bounding_box get_aabb() { return axis_aligned_bounding_box( aabb ); }

	int offset_setting = 1;
	float left_width = 0.f;
	float right_width = 0.f;

	float left_len = 0.f;
	float right_len = 0.f;
	float center_len = 0.f;

	int lane_edited = -1;
private:
	bool force_markers_shown = false;
	bool lock_edit_window_open = false;

	float left_offset = 0.f;

	std::vector< lane > local_merged_lanes = {};

	int id;
	axis_aligned_bounding_box aabb;

	// Point (P), Handle (H) structure:
	// (Start)->P ( H H P ) * ( n + 1 )
	glm::vec2 start_point = glm::vec2( 0.f, 0.f );
	std::vector<bezier_segment> bezier_segments;
	
	std::vector< road_point > road_points = {};

	void draw_quad_into_line_mesh( std::vector< GLuint >& indices, std::vector< vertex >& vertices, const glm::vec2& point_a, const glm::vec2& point_b, const glm::vec2& point_c, const glm::vec2& point_d, const glm::vec3& color );
	void marker_moved_callback( marker_moved_arg arg );

	const glm::vec3 aabb_outline_color = glm::vec3(121, 186, 240) / 255.f;
	const glm::vec3 not_allowed_vertex_color = glm::vec3( 252, 247, 243 ) / 255.f;
	const glm::vec3 allowed_vertex_color = glm::vec3(121, 186, 240) / 255.f;
};