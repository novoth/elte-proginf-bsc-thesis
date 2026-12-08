#pragma once

#include <glm/glm.hpp>
#include <stdexcept>
#include <cstdlib>

#include "util/U_ogl.h"

enum Lane_type { ROAD, PAVEMENT, BIKE, GRASS };

static const char* const Lane_type_strings[] = {
	"Road",
	"Pavement",
	"Bike path",
	"Grass",
};

struct Lane {
	std::string name;
	Lane_type type;
	float width;

	Lane() {
		std::stringstream ss;
		ss << "Lane #" << rand() % 9000 + 1000;
		name = ss.str().c_str();
		type = ROAD;
		width = 1.f;
	}
};

struct Bezier_segment {
	Bezier_segment( glm::vec2 start_handle, glm::vec2 end_handle, glm::vec2 end_point ) {
		this->start_handle = start_handle;
		this->end_handle = end_handle;
		this->end_point = end_point;
	}

	glm::vec2 start_handle; // start: previous segment end
	glm::vec2 end_handle;
	glm::vec2 end_point;
};

struct Road_exp {
	Mesh road_mesh;
	std::vector< Marker > markers;

	OGL_obj road_gpu;
};

class Road
{
public:
	Road( int in_id );
	~Road();

	glm::vec2 sample_bezier_segment( const int segment_id, const float t );
	float sample_curvature_auto_segment( const float t );
	glm::vec2 sample_bezier_auto_segment( const float t );
	glm::vec2 sample_bezier_derivative_auto( const int& derivative, const float& t );
	std::vector<Marker> get_road_markers();

	void set_position( const int segment_idx, const int point_inside_segment, const glm::vec2 new_position );

	int segment_count() const { return ( int )bezier_segments.size(); };

	int get_id() { return id; }

	Mesh generate_road_mesh( const float& d_t );

	float tmp_left = 2.f;
	float tmp_right = 1.f;

	std::vector< Lane > lanes = {};

	Road_exp road_export;

	bool markers_shown = true;

	void extend_segment( bool from_front = false );
	void remove_segment( bool from_front = false );

	void regenerate_markers();
	void regenerate_road( const float& resolution = 0.01f );

	std::function< void() > deselect_marker_callback = nullptr;

	bool a = false;
	bool b = false;
private:

	glm::vec2 stored_uv = glm::vec2( 0.f, 0.f );

	int id;
	AABB aabb;

	// Point (P), Handle (H) structure:
	// (Start)->P ( H H P ) * ( n + 1 )
	glm::vec2 start_point = glm::vec2( 0.f, 0.f );
	std::vector<Bezier_segment> bezier_segments;
	
	std::vector< Road_point > road_points = {};

	void draw_quad_into_line_mesh( std::vector< GLuint >& indices, std::vector< Vertex >& vertices, const glm::vec2& point_a, const glm::vec2& point_b, const glm::vec2& point_c, const glm::vec2& point_d, const glm::vec3& color );
	void marker_moved_callback( Marker_moved_arg arg );

	const glm::vec3 aabb_outline_color = glm::vec3( 187, 217, 157 ) / 255.f;
	const glm::vec3 not_allowed_vertex_color = glm::vec3( 255, 0, 0 ) / 255.f;
	const glm::vec3 allowed_vertex_color = glm::vec3( 51, 51, 49 ) / 255.f;
};