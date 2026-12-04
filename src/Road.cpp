#include "Road.h"

Road::Road( int in_id ) {
	id = in_id;
	aabb = AABB();
	lanes.emplace_back( Lane() );
}

Road::~Road() {

}

glm::vec2 Road::sample_bezier_auto_segment( const float t ) {
	if ( t < 0 ) {
		throw std::exception( "Negative t value." );
	}

	int segment_id = ( int )floor( t );
	float remainder = t - segment_id;

	if ( segment_id >= segment_count() ) {
		segment_id = segment_count();
		remainder = 0.f;
	}

	return sample_bezier_segment( segment_id, remainder );
}

float Road::sample_curvature_auto_segment( const float t ) {
	if ( t < 0 ) {
		throw std::exception( "Negative t value." );
	}

	int segment_id = ( int )floor( t );
	float remainder = t - segment_id;

	if ( segment_id >= segment_count() ) {
		segment_id = segment_count() - 1;
		remainder = 1.f;
	}

	Bezier_segment segment = bezier_segments[ segment_id ];
	glm::vec2 a = start_point;
	if ( segment_id != 0 ) {
		a = bezier_segments[ segment_id - 1 ].end_point;
	}

	return get_bezier_signed_curve_radius( a, segment.start_handle, segment.end_handle, segment.end_point, remainder );
}

glm::vec2 Road::sample_bezier_segment( const int segment_id, const float t ) {
	if ( segment_id == segment_count() && t < 0.001f ) { return bezier_segments[ segment_id - 1 ].end_point; }
	if ( segment_id > segment_count() || segment_id < 0 ) { throw std::invalid_argument( "segment_id out of range" ); }

	glm::vec2 segment_start_point( 0.f, 0.f );
	if ( segment_id > 0 ) {
		segment_start_point = bezier_segments[ segment_id - 1 ].end_point;
	} else {
		segment_start_point = start_point;
	}

	Bezier_segment current_segment = bezier_segments[ segment_id ];
	return bezier( segment_start_point, current_segment.start_handle, current_segment.end_handle, current_segment.end_point, t );
}

glm::vec2 Road::sample_bezier_derivative_auto( const int& derivative, const float& t ) {
	if ( derivative < 0 || derivative > 2 ) {
		throw new std::exception( "Unexpected derivative id: %d", derivative );
	}
	else if ( t < 0 ) {
		throw std::exception( "Negative t value." );
	} else if ( derivative == 0 ) {
		return sample_bezier_auto_segment( t );
	}

	int segment_id = ( int )floor( t );
	float remainder = t - segment_id;

	if ( segment_id >= segment_count() ) {
		segment_id = segment_count() - 1;
		remainder = 1.f;
	}

	Bezier_segment segment = bezier_segments[ segment_id ];
	glm::vec2 a = start_point;
	if ( segment_id != 0 ) {
		a = bezier_segments[ segment_id - 1 ].end_point;
	}

	if ( derivative == 1 ) {
		return bezier_1der( a, segment.start_handle, segment.end_handle, segment.end_point, remainder );
	} else {
		return bezier_2der( a, segment.start_handle, segment.end_handle, segment.end_point, remainder );
	}
}

std::vector<Marker> Road::get_road_markers() {
	std::vector<Marker> return_markers = {};

	Marker start_m( &start_point );
	start_m.set_id( fill_marker_id( 0, 0 ) );
	return_markers.push_back( start_m );

	for ( int i = 0; i < bezier_segments.size(); ++i ) {
		Marker start_handle_m( &bezier_segments[ i ].start_handle );
		start_handle_m.set_id( fill_marker_id( i, 1 ) );
		return_markers.push_back(start_handle_m);

		Marker end_handle_m( &bezier_segments[ i ].end_handle );
		end_handle_m.set_id( fill_marker_id( i, 2 ) );
		return_markers.push_back(end_handle_m);

		Marker end_point_m( &bezier_segments[ i ].end_point );
		end_point_m.set_id( fill_marker_id( i, 3 ) );
		return_markers.push_back(end_point_m);
	}

	return return_markers;
}

void Road::add_segment( Bezier_segment new_segment ) {
	if ( bezier_segments.size() < 64 ) {
		bezier_segments.push_back( new_segment );
	}
}

void Road::set_position( const int segment_idx, const int point_inside_segment, const glm::vec2 new_pos ) {
	if ( segment_idx == -1 ) {
		start_point = new_pos;
	}
}

void Road::remove_segment( const int& segment_idx ) {
	if ( segment_idx < 1 || segment_idx >= segment_count() ) {
		return;
	}

	bezier_segments.erase( bezier_segments.begin() + segment_idx ); 
}

void Road::draw_quad_into_line_mesh( std::vector< GLuint >& indices, std::vector< Vertex >& vertices, const glm::vec2& point_a, const glm::vec2& point_b, const glm::vec2& point_c, const glm::vec2& point_d, const glm::vec3& color ) {
	if ( !vertices.empty() ) {
		Vertex last = vertices.back();
		last.normal = glm::vec3( 0.f, 0.f, 0.f );
		indices.push_back( ( GLuint )vertices.size() );
		vertices.push_back( last );
	}

	Vertex a;
	a.pos = vec2_to_vec3_y0( point_a );
	a.normal = glm::vec3( 0.f, 0.f, 0.f );

	indices.push_back( ( GLuint )vertices.size() );
	vertices.push_back( a );

	a.normal = color;
	indices.push_back( ( GLuint )vertices.size() );
	vertices.push_back( a );

	Vertex b;
	b.pos = vec2_to_vec3_y0( point_b );
	b.normal = color;

	indices.push_back( ( GLuint )vertices.size() );
	vertices.push_back( b );

	Vertex c;
	c.pos = vec2_to_vec3_y0( point_c );
	c.normal = color;

	indices.push_back( ( GLuint )vertices.size() );
	vertices.push_back( c );

	Vertex d;
	d.pos = vec2_to_vec3_y0( point_d );
	d.normal = color;

	indices.push_back( ( GLuint )vertices.size() );
	vertices.push_back( d );

	a.normal = color;
	indices.push_back( ( GLuint )vertices.size() );
	vertices.push_back( a );
}

Mesh Road::generate_road_mesh( const float& d_t ) {
	aabb.invalidate();
	Mesh ret_mesh;

	if ( tmp_left + tmp_right < 0.01f ) {
		return ret_mesh;
	}

	std::vector< Vertex > vertices = {};
	std::vector< GLuint > indices = {};

	std::vector< glm::vec2 > right_points = {};
	std::vector< glm::vec2 > left_points = {};

	road_points.clear();

	const float t_max = ( float )segment_count();
	bool found_problems = false;

	for ( float t = 0.f; t <= t_max; t += d_t ) {

		Road_point p;
		p.pos = sample_bezier_auto_segment( t );
		p.forward = glm::normalize( sample_bezier_derivative_auto( 1, t ) );
		p.signed_curve_radius = sample_curvature_auto_segment( t );
		p.t_sample = t;
		p.allowed = !( ( p.signed_curve_radius > 0.0f && tmp_right > p.signed_curve_radius ) || ( p.signed_curve_radius < 0.0f && tmp_left > -p.signed_curve_radius ) );
		if ( !found_problems && !p.allowed ) {
			found_problems = true;
		}

		glm::vec2 new_right = p.pos - tmp_right * rot_right( p.forward );
		glm::vec2 new_left = p.pos + tmp_left * rot_right( p.forward );

		right_points.push_back( new_right );
		left_points.push_back( new_left );

		aabb.include( new_right );
		aabb.include( new_left );

		road_points.push_back( p );

		if ( t > t_max - d_t && t < t_max ) {
			t = t_max - d_t;
		}
	}

	std::vector< glm::vec2 > combined_circular_linestrip = {};
	for ( int i = 0; i < static_cast< int >( left_points.size() ); ++i ) {
		combined_circular_linestrip.push_back( left_points[ i ] );
	}
	for ( int i = static_cast< int >( right_points.size() ) - 1; i >= 0; --i ) {
		combined_circular_linestrip.push_back( right_points[ i ] );
	}
	if ( !left_points.empty() ) {
		combined_circular_linestrip.push_back( left_points[ 0 ] );
	}

	std::vector< glm::vec2 > intersections = get_linestrips_self_intersections( combined_circular_linestrip );

	if ( !found_problems && !intersections.empty() ) {
		found_problems = true;
	}

	if ( found_problems ) {
		draw_quad_into_line_mesh( indices, vertices, aabb.x_min_y_min(), aabb.x_min_y_max(), aabb.x_max_y_max(), aabb.x_max_y_min(), aabb_outline_color );

		Vertex last_vtx = vertices.back();
		last_vtx.normal = glm::vec3( 0.f, 0.f, 0.f );
		indices.push_back( ( GLuint )vertices.size() );
		vertices.push_back( last_vtx );

		Vertex fst_vtx = vertices.back();
		fst_vtx.pos = vec2_to_vec3_y0( right_points[ 0 ] );
		fst_vtx.normal = glm::vec3( 0.f, 0.f, 0.f );
		indices.push_back( ( GLuint )vertices.size() );
		vertices.push_back( fst_vtx );

		const int size = static_cast< int >( road_points.size() );
		for ( int i = 0; i < size; ++i ) {
			Vertex v;
			v.pos = vec2_to_vec3_y0( right_points[ i ] );
			if ( road_points[ i ].allowed ) {
				v.normal = allowed_vertex_color;
			} else {
				v.normal = not_allowed_vertex_color;
			}

			indices.push_back( ( GLuint )vertices.size() );
			vertices.push_back( v );
		}
		for ( int i = size - 1; i >= 0; --i ) {
			Vertex v;
			v.pos = vec2_to_vec3_y0( left_points[ i ] );
			if ( road_points[ i ].allowed ) {
				v.normal = allowed_vertex_color;
			} else {
				v.normal = not_allowed_vertex_color;
			}

			indices.push_back( ( GLuint )vertices.size() );
			vertices.push_back( v );
		}
		{
			Vertex v;
			v.pos = vec2_to_vec3_y0( right_points[ 0 ] );
			if ( road_points[ 0 ].allowed ) {
				v.normal = allowed_vertex_color;
			} else {
				v.normal = not_allowed_vertex_color;
			}

			indices.push_back( ( GLuint )vertices.size() );
			vertices.push_back( v );
		}

		int intersection_shown_count = 0;
		for ( glm::vec2 intersection : intersections ) {
			draw_quad_into_line_mesh( indices, vertices, intersection + glm::vec2( -.2, -.2 ), intersection + glm::vec2( .2f, -0.2f ), intersection + glm::vec2( .2f, .2f ), intersection + glm::vec2( -.2f, .2f ), not_allowed_vertex_color );
			if ( ++intersection_shown_count > 10 ) {
				break;
			}
		}
		
		ret_mesh.is_lines = true;
	} else {
		int i = 0;
		for ( const Road_point& p : road_points ) {
			Vertex right;
			right.pos = vec2_to_vec3_y0( right_points[ i ] );
			right.uv = glm::vec2( 0.0f, 0.0f );
			right.normal = glm::vec3( 1.f, 0.f, 1.f );
			if ( !p.allowed ) {
				right.uv = glm::vec2( -1.0f, 0.0f );
			}
			vertices.push_back( right );

			Vertex left;
			left.pos = vec2_to_vec3_y0( left_points[ i ] );
			left.uv = glm::vec2( 0.0f, 0.0f );
			left.normal = glm::vec3( 1.f, 0.f, 1.f );
			if ( !p.allowed ) {
				left.uv = glm::vec2( -1.0f, 0.0f );
			}
			vertices.push_back( left );

			++i;
		}
		indices = triangulate_road( static_cast< int >( road_points.size() ) );
	}

	ret_mesh.vertices = vertices;
	ret_mesh.indices = indices;

	return ret_mesh;
}