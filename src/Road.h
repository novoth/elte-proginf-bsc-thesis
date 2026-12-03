#pragma once

#include <glm/glm.hpp>
#include <stdexcept>

#include "util/U_ogl.h"

enum Lane_type { ROAD, PAVEMENT, BIKE, GRASS };

struct Lane {
	Lane_type type;
	float width;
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
	void add_segment( Bezier_segment new_segment );
	void remove_segment( const int& segment_idx );

	int segment_count() { return ( int )bezier_segments.size(); };

	int get_id() { return id; }

	Mesh generate_road_mesh( const float& d_t );
	
	float tmp_left = 2.f;
	float tmp_right = 1.f;
private:

	int id;

	// Point (P), Handle (H) structure:
	// (Start)->P ( H H P ) * ( n + 1 )
	glm::vec2 start_point = glm::vec2( 0.f, 0.f );
	std::vector<Bezier_segment> bezier_segments;
	
	std::vector< Road_point > road_points = {};

};