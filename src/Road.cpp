#include "road.h"

road::road( int in_id ) {
	id = in_id;
	aabb = axis_aligned_bounding_box();
	lanes.emplace_back( lane() );
}

road::~road() {
}

glm::vec2 road::sample_bezier_auto_segment( const float t ) {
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

float road::sample_curvature_auto_segment( const float t ) {
	if ( t < 0 ) {
		throw std::exception( "Negative t value." );
	}

	int segment_id = ( int )floor( t );
	float remainder = t - segment_id;

	if ( segment_id >= segment_count() ) {
		segment_id = segment_count() - 1;
		remainder = 1.f;
	}

	bezier_segment segment = bezier_segments[ segment_id ];
	glm::vec2 a = start_point;
	if ( segment_id != 0 ) {
		a = bezier_segments[ segment_id - 1 ].end_point;
	}

	return get_bezier_signed_curve_radius( a, segment.start_handle, segment.end_handle, segment.end_point, remainder );
}

glm::vec2 road::sample_bezier_segment( const int segment_id, const float t ) {
	if ( segment_id == segment_count() && t < 0.001f ) { return bezier_segments[ segment_id - 1 ].end_point; }
	if ( segment_id > segment_count() || segment_id < 0 ) { throw std::invalid_argument( "segment_id out of range" ); }

	glm::vec2 segment_start_point( 0.f, 0.f );
	if ( segment_id > 0 ) {
		segment_start_point = bezier_segments[ segment_id - 1 ].end_point;
	} else {
		segment_start_point = start_point;
	}

	bezier_segment current_segment = bezier_segments[ segment_id ];
	return bezier( segment_start_point, current_segment.start_handle, current_segment.end_handle, current_segment.end_point, t );
}

glm::vec2 road::sample_bezier_derivative_auto( const int& derivative, const float& t ) {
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

	bezier_segment segment = bezier_segments[ segment_id ];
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

void road::marker_moved_callback( marker_moved_arg arg ) {
	unsigned int segment_id = 0;
	unsigned int point_id = 0;
	
	read_marker_id( arg.id, segment_id, point_id );
	
	switch ( point_id ) {
	// start point
	case 0:
		{
			marker_id affected_marker_id = fill_marker_id( 0, 1 );
	
			for ( marker& current_marker : road_export.markers ) {
				if ( current_marker.get_id() == affected_marker_id ) {
					current_marker.set_base_pos( current_marker.get_base_pos() + arg.delta, false );
	
					break;
				}
			}
		}
	
		break;
	// start handle
	case 1:
		if ( segment_id != 0 ) {
			marker_id affected_marker_id = fill_marker_id( segment_id - 1, 2 );
			marker_id pivot_marker_id = fill_marker_id( segment_id - 1, 3 );
				
			glm::vec2 moved_marker_pos( 0.f, 0.f );
			glm::vec2 pivot_pos( 0.f, 0.f );
	
			for ( marker& current_marker : road_export.markers ) {
				if ( current_marker.get_id() == pivot_marker_id ) {
					pivot_pos = current_marker.get_base_pos();
				} else if ( current_marker.get_id() == arg.id ) {
					moved_marker_pos = current_marker.get_base_pos();
				}
			}
	
			for ( marker& current_marker : road_export.markers ) {
				if ( current_marker.get_id() == affected_marker_id ) {
					glm::vec2 other_handle_diff = ( current_marker.get_base_pos() - pivot_pos );
	
					glm::vec2 diff = glm::normalize( pivot_pos - moved_marker_pos );
					current_marker.set_base_pos( pivot_pos + diff * glm::length( other_handle_diff ), false );
	
					break;
				}
			}
		}
	
		break;
	// end handle
	case 2:
		{	
			marker_id affected_marker_id;
			try {
				affected_marker_id = fill_marker_id( segment_id + 1, 1 );
			} catch ( std::exception ) {
				break;
			}
			marker_id pivot_marker_id = fill_marker_id( segment_id, 3 );
	
			glm::vec2 moved_marker_pos( 0.f, 0.f );
			glm::vec2 pivot_pos( 0.f, 0.f );
	
			for ( marker& current_marker : road_export.markers ) {
				if ( current_marker.get_id() == pivot_marker_id ) {
					pivot_pos = current_marker.get_base_pos();
				} else if ( current_marker.get_id() == arg.id ) {
					moved_marker_pos = current_marker.get_base_pos();
				}
			}
	
			for ( marker& current_marker : road_export.markers ) {
				if ( current_marker.get_id() == affected_marker_id ) {
					glm::vec2 other_handle_diff = ( current_marker.get_base_pos() - pivot_pos );
	
					glm::vec2 diff = glm::normalize( pivot_pos - moved_marker_pos );
					current_marker.set_base_pos( pivot_pos + diff * glm::length( other_handle_diff ), false );

					break;
				}
			}
		}
	
		break;
	// end point
	case 3:
		{
			marker_id prev_marker_id = fill_marker_id( segment_id, 2 );
			marker_id next_marker_id;
	
			try {
				next_marker_id = fill_marker_id( segment_id + 1, 1 );
			} catch ( std::exception ) {
				break;
			}
	
			for ( marker& current_marker : road_export.markers ) {
				if ( current_marker.get_id() == prev_marker_id || current_marker.get_id() == next_marker_id ) {
					current_marker.set_base_pos( current_marker.get_base_pos() + arg.delta, false );
				}
			}
		}
	
		break;
	default:
		break;
	}
	
	regenerate_road( 0.2f );
}

std::vector< marker > road::get_road_markers() {
	std::vector<marker> return_markers = {};

	marker start_m( this, &start_point, [ this ]( marker_moved_arg arg ) { marker_moved_callback( arg ); } );
	start_m.set_offset( glm::vec2( -.5f, -.5f ) );
	start_m.set_id( fill_marker_id( 0, 0 ) );
	return_markers.emplace_back( start_m );

	for ( int i = 0; i < bezier_segments.size(); ++i ) {
		marker start_handle_m( this, &bezier_segments[ i ].start_handle, [ this ]( marker_moved_arg arg ) { marker_moved_callback( arg ); } );
		start_handle_m.set_id( fill_marker_id( i, 1 ) );
		start_handle_m.set_offset( glm::vec2( -.5f, -.5f ) );
		return_markers.push_back(start_handle_m);

		marker end_handle_m( this, &bezier_segments[ i ].end_handle, [ this ]( marker_moved_arg arg ) { marker_moved_callback( arg ); } );
		end_handle_m.set_id( fill_marker_id( i, 2 ) );
		end_handle_m.set_offset( glm::vec2( -.5f, -.5f ) );
		return_markers.push_back(end_handle_m);

		marker end_point_m( this, &bezier_segments[ i ].end_point, [ this ]( marker_moved_arg arg ) { marker_moved_callback( arg ); } );
		end_point_m.set_id( fill_marker_id( i, 3 ) );
		end_point_m.set_offset( glm::vec2( -.5f, -.5f ) );
		return_markers.push_back(end_point_m);
	}

	return return_markers;
}

void road::set_start_position( const glm::vec2& pos ) {
	const glm::vec2 diff = pos - start_point;

	start_point = pos;

	for ( bezier_segment& current_segment : bezier_segments ) {
		current_segment.start_handle += diff;
		current_segment.end_handle += diff;
		current_segment.end_point += diff;
	}
}

void road::draw_quad_into_line_mesh( std::vector< GLuint >& indices, std::vector< vertex >& vertices, const glm::vec2& point_a, const glm::vec2& point_b, const glm::vec2& point_c, const glm::vec2& point_d, const glm::vec3& color ) {
	if ( !vertices.empty() ) {
		vertex last = vertex( vertices.back() );
		last.tex_id = -10.f;
		last.normal = glm::vec3( 0.f, 0.f, 0.f );
		indices.push_back( ( GLuint )vertices.size() );
		vertices.push_back( last );
	}

	vertex a;
	a.pos = vec2_to_vec3_y0( point_a );
	a.tex_id = -10.f;
	a.normal = glm::vec3( 0.f, 0.f, 0.f );

	indices.push_back( ( GLuint )vertices.size() );
	vertices.push_back( a );

	a.normal = color;
	a.tex_id = -1.f;
	indices.push_back( ( GLuint )vertices.size() );
	vertices.push_back( a );

	vertex b;
	b.tex_id = -1.f;
	b.pos = vec2_to_vec3_y0( point_b );
	b.normal = color;

	indices.push_back( ( GLuint )vertices.size() );
	vertices.push_back( b );

	vertex c;
	c.tex_id = -1.f;
	c.pos = vec2_to_vec3_y0( point_c );
	c.normal = color;

	indices.push_back( ( GLuint )vertices.size() );
	vertices.push_back( c );

	vertex d;
	d.tex_id = -1.f;
	d.pos = vec2_to_vec3_y0( point_d );
	d.normal = color;

	indices.push_back( ( GLuint )vertices.size() );
	vertices.push_back( d );

	a.normal = color;
	indices.push_back( ( GLuint )vertices.size() );
	vertices.push_back( a );

	a.normal = color;
	a.tex_id = -10.f;
	indices.push_back( ( GLuint )vertices.size() );
	vertices.push_back( a );
}

mesh road::generate_road_mesh( const float& d_t ) {
	mesh ret_mesh = {};
	if ( segment_count() < 1 ) {
		return ret_mesh;
	}

	regenerate_local_merged_lanes();

	float width = get_width();
	left_width = + left_offset;
	right_width = width - left_offset;

	aabb.invalidate();

	// should not run with lanes.size() >= 1
	if ( left_width + right_width < 0.01f ) {
		return ret_mesh;
	}

	std::vector< vertex > vertices = {};
	std::vector< GLuint > indices = {};

	std::vector< glm::vec2 > right_points = {};
	std::vector< glm::vec2 > left_points = {};

	road_points.clear();

	const float t_max = ( float )segment_count();
	bool found_problems = false;

	// create and fill information of road points
	for ( float t = 0.f; t <= t_max; t += d_t ) {
		road_point p;
		p.pos = sample_bezier_auto_segment( t );
		p.forward = glm::normalize( sample_bezier_derivative_auto( 1, t ) );
		p.right = rot_right( p.forward );
		p.signed_curve_radius = sample_curvature_auto_segment( t );
		p.t_sample = t;
		p.allowed = !( ( p.signed_curve_radius > 0.0f && right_width > p.signed_curve_radius ) || ( p.signed_curve_radius < 0.0f && left_width > -p.signed_curve_radius ) );
		if ( !found_problems && !p.allowed ) {
			found_problems = true;
		}

		glm::vec2 new_left = p.pos - left_width * p.right;
		glm::vec2 new_right = p.pos + right_width * p.right;

		right_points.push_back( new_right );
		left_points.push_back( new_left );

		aabb.include( new_right );
		aabb.include( new_left );

		road_points.push_back( p );

		if ( t > t_max - d_t && t < t_max ) {
			t = t_max - d_t;
		}
	}

	// setup circular outline for linestip rendering
	road_export.outline_circular_linestrip.clear();
	for ( int i = 0; i < static_cast< int >( left_points.size() ); ++i ) {
		road_export.outline_circular_linestrip.push_back( left_points[ i ] );
	}
	for ( int i = static_cast< int >( right_points.size() ) - 1; i >= 0; --i ) {
		road_export.outline_circular_linestrip.push_back( right_points[ i ] );
	}

	// this codepath does not run
	if ( !left_points.empty() ) {
		road_export.outline_circular_linestrip.push_back( left_points[ 0 ] );
	}

	// create linestrip for road selection outline rendering
	clean_ogl_obj( road_export.outline_gpu );
	road_export.outline_mesh.vertices.clear();
	road_export.outline_mesh.indices.reserve( road_export.outline_circular_linestrip.size() );
	road_export.outline_mesh.indices.clear();
	road_export.outline_mesh.indices.reserve( road_export.outline_circular_linestrip.size() * 2 );
	road_export.outline_mesh.is_lines = true;
	for ( glm::vec2 pos : road_export.outline_circular_linestrip ) {
		vertex v;
		v.pos = vec2_to_vec3_y0( pos );
		v.uv = v.pos;
		v.normal = glm::vec3( 0.f, 1.f, 0.f );
		v.tex_id = 5.f;

		road_export.outline_mesh.indices.push_back( static_cast< GLuint >( road_export.outline_mesh.vertices.size() ) );
		road_export.outline_mesh.vertices.push_back( v );
	}
	road_export.outline_gpu = create_obj_from_mesh( road_export.outline_mesh );

	// test for self intersections including ones by curve radius overstepping
	std::vector< glm::vec2 > intersections = get_linestrip_self_intersections( road_export.outline_circular_linestrip );
	if ( !found_problems && !intersections.empty() ) {
		found_problems = true;
	}

	// fill actual road geometry for triangle or linestrip rendering
	if ( found_problems ) {
		// linestrip rendering will be used
		draw_quad_into_line_mesh( indices, vertices, aabb.x_min_y_min(), aabb.x_min_y_max(), aabb.x_max_y_max(), aabb.x_max_y_min(), aabb_outline_color );

		vertex last_vtx = vertices.back();
		last_vtx.tex_id = -10.f;
		last_vtx.normal = glm::vec3( 0.f, 0.f, 0.f );
		indices.push_back( ( GLuint )vertices.size() );
		vertices.push_back( last_vtx );

		vertex fst_vtx = vertices.back();
		fst_vtx.tex_id = -10.f;
		fst_vtx.pos = vec2_to_vec3_y0( right_points[ 0 ] );
		fst_vtx.normal = glm::vec3( 0.f, 0.f, 0.f );
		indices.push_back( ( GLuint )vertices.size() );
		vertices.push_back( fst_vtx );

		const int size = static_cast< int >( road_points.size() );
		for ( int i = 0; i < size; ++i ) {
			vertex v;
			v.pos = vec2_to_vec3_y0( right_points[ i ] );
			v.tex_id = -1.f;
			if ( road_points[ i ].allowed ) {
				v.normal = allowed_vertex_color;
			} else {
				v.normal = not_allowed_vertex_color;
			}

			indices.push_back( ( GLuint )vertices.size() );
			vertices.push_back( v );
		}
		for ( int i = size - 1; i >= 0; --i ) {
			vertex v;
			v.pos = vec2_to_vec3_y0( left_points[ i ] );
			v.tex_id = -1.f;
			if ( road_points[ i ].allowed ) {
				v.normal = allowed_vertex_color;
			} else {
				v.normal = not_allowed_vertex_color;
			}

			indices.push_back( ( GLuint )vertices.size() );
			vertices.push_back( v );
		}
		{
			vertex v;
			v.pos = vec2_to_vec3_y0( right_points[ 0 ] );
			v.tex_id = -1.f;
			if ( road_points[ 0 ].allowed ) {
				v.normal = allowed_vertex_color;
			} else {
				v.normal = not_allowed_vertex_color;
			}

			indices.push_back( ( GLuint )vertices.size() );
			vertices.push_back( v );
		}
		
		ret_mesh.is_lines = true;
		road_export.valid = false;
	} else {
		// triangle rendering will be used
		float used_tex_id = -1.f;
		float cummulative_width = 0.f;
		int lane_indices_offset = 0;

		// create separate geometry for merged lanes instead of regular lanes so as to cut down on memory usage
		for ( const lane& merged_lane : local_merged_lanes ) {
			switch ( merged_lane.type ) {
				case lane_type::ROAD:
					used_tex_id = 1.f;
					break;
				case lane_type::PAVEMENT:
					used_tex_id = 2.f;
					break;
				case lane_type::BIKE:
					used_tex_id = 3.f;
					break;
				case lane_type::GRASS:
					used_tex_id = 4.f;
					break;
			}

			int i = 0;
			for ( const road_point& p : road_points ) {
				vertex right;
				right.pos = vec2_to_vec3_y0( left_points[ i ] + cummulative_width * p.right );
				if ( merged_lane.raised ) {
					right.pos.y = 0.15f;
				}
				right.tex_id = used_tex_id;
				right.uv = glm::vec2( right.pos.x, right.pos.z );
				right.normal = glm::vec3( 1.f, 0.f, 1.f );
				if ( !p.allowed ) {
					right.tex_id = -1.f;
				}
				vertices.push_back( right );

				vertex left;
				left.pos = vec2_to_vec3_y0( left_points[ i ] + ( cummulative_width + merged_lane.width ) * p.right );
				if ( merged_lane.raised ) {
					left.pos.y = 0.15f;
				}
				left.tex_id = used_tex_id;
				left.uv = glm::vec2( left.pos.x, left.pos.z );
				left.normal = glm::vec3( 1.f, 0.f, 1.f );
				if ( !p.allowed ) {
					left.tex_id = -1.f;
				}
				vertices.push_back( left );

				++i;
			}

			// not real triangulation, because it has a triangle_strip-like geometry
			std::vector< GLuint > current_merged_lane_indices = triangulate_road( static_cast< int >( road_points.size() ), lane_indices_offset );
			indices.insert( indices.end(), current_merged_lane_indices.begin(), current_merged_lane_indices.end() );

			cummulative_width += merged_lane.width;
			lane_indices_offset = static_cast< int >( vertices.size() );
		}
		road_export.valid = true;
	}

	ret_mesh.vertices = vertices;
	ret_mesh.indices = indices;

	// testing arc length calculation with right offsets
	left_len = get_road_length_with_right_offset( 0.f, static_cast< float >( segment_count() ), -left_width );
	right_len = get_road_length_with_right_offset( 0.f, static_cast< float >( segment_count() ), right_width );
	center_len = get_road_length_with_right_offset( 0.f, static_cast< float >( segment_count() ), 0.f );

	return ret_mesh;
}

void road::regenerate_markers() {
	if ( deselect_marker_callback != nullptr ) {
		deselect_marker_callback();
	}
	road_export.markers = get_road_markers();
}

void road::regenerate_road( const float& resolution ) {
	clean_ogl_obj( road_export.road_gpu );
	road_export.road_mesh = generate_road_mesh( resolution );
	
	road_export.road_gpu = create_obj_from_mesh( road_export.road_mesh );
}

void road::extend_segment( bool from_front ) {
	if ( from_front ) {
		glm::vec2 diff = start_point - bezier_segments[ 0 ].start_handle;
		bezier_segments.insert( bezier_segments.begin(), bezier_segment( start_point + diff * 2.f, start_point + diff * 1.f, start_point ) );
		start_point = start_point + diff * 3.f;
	} else {
		const int segment_size = segment_count();
		if ( segment_size == 0 ) {
			const glm::vec2 extend_dir( 4.1f, 0.f );
			bezier_segment new_segment = bezier_segment( start_point + extend_dir, start_point + extend_dir * 2.f, start_point + extend_dir * 3.f );

			bezier_segments.push_back( new_segment );
		} else if ( static_cast< int >( bezier_segments.size() ) < 64 ) {
			const glm::vec2 old_end_point = bezier_segments.back().end_point;
			glm::vec2 extend_dir = old_end_point - bezier_segments.back().end_handle;
			bezier_segment new_segment = bezier_segment( old_end_point + extend_dir, old_end_point + extend_dir * 2.f, old_end_point + extend_dir * 3.f );

			bezier_segments.push_back( new_segment );
		}
	}

	regenerate_road();
	regenerate_markers();
}

void road::remove_segment( bool from_front ) {
	if ( segment_count() <= 1 ) {
		return;
	}

	if ( from_front ) {
		start_point = bezier_segments[ 0 ].end_point;
		bezier_segments.erase( bezier_segments.begin() );
	} else {
		bezier_segments.erase( bezier_segments.end() - 1 );
	}

	regenerate_road();
	regenerate_markers();
}

float road::get_width() const {
	float sum = 0.f;

	for ( const lane& current_lane : lanes ) {
		sum += current_lane.width;
	}

	return sum;
}

void road::regenerate_local_merged_lanes() {
	local_merged_lanes.clear();

	if ( lanes.empty() ) {
		throw std::exception( "lanes list should never be empty..." );
	}

	lane_type current_type = GRASS;
	bool current_raised = false;
	float current_width = 0.f;
	for ( lane& current_lane : lanes ) {
		if ( current_width == 0.f ) {
			current_type = current_lane.type;
		}

		if ( current_type != current_lane.type || current_raised != current_lane.raised ) {
			std::stringstream ss;
			ss << "Gen #" << local_merged_lanes.size();
			local_merged_lanes.push_back( lane( ss.str().c_str(), current_type, current_width, current_raised ) );

			current_type = current_lane.type;
			current_width = current_lane.width;
			current_raised = current_lane.raised;
		} else {
			current_width += current_lane.width;
		}
	}
	std::stringstream ss;
	ss << "Gen #" << local_merged_lanes.size();
	local_merged_lanes.push_back( lane( ss.str().c_str(), current_type, current_width, current_raised ) );

	offset_setting_changed();
}

void road::offset_setting_changed() {
	const int max_offset_setting = get_offset_setting_option_count();
	if ( offset_setting < 0 ) {
		offset_setting = 0;
	} else if ( offset_setting > max_offset_setting ) {
		offset_setting = max_offset_setting;
	}

	if ( offset_setting == 0 ) {
		left_offset = 0.f;
		return;
	}

	const int which_lane = ( offset_setting - 1 ) / 2;
	const int lane_middle_or_end = offset_setting % 2;
	int i = 0;
	float cummulative_width = 0.f;
	for ( lane& current_lane : lanes ) {
		if ( i == which_lane ) {
			if ( lane_middle_or_end == 1 ) {
				cummulative_width += current_lane.width / 2.f;
			} else {
				cummulative_width += current_lane.width;
			}

			left_offset = cummulative_width;
			return;
		} else {
			cummulative_width += current_lane.width;
		}
		++i;
	}
}

float road::get_closest_parameter_to_road( const glm::vec2& p, glm::vec2* ret ) {
	float min_sqr_dist = -1.f;
	float closest_t = -1.f;
	int closest_t_segment = -1;
	glm::vec2 closest_point = glm::vec2( 0.f );
	for ( int i = 0; i < static_cast< int >( bezier_segments.size() ); ++i ) {
		glm::vec2 a = start_point;
		if ( i > 0 ) {
			a = bezier_segments[ i - 1 ].end_point;
		}
		const glm::vec2 b = bezier_segments[ i ].start_handle;
		const glm::vec2 c = bezier_segments[ i ].end_handle;
		const glm::vec2 d = bezier_segments[ i ].end_point;
		glm::vec2 current_point = glm::vec2( 0.f, 0.f );

		float current_t = closest_bezier_param_to_point( a, b, c, d, p, &current_point );

		const glm::vec2 diff = p - current_point;
		const float current_sqr_dist = glm::dot( diff, diff );
		if ( min_sqr_dist == -1 || current_sqr_dist < min_sqr_dist ) {
			min_sqr_dist = current_sqr_dist;
			closest_t = current_t;
			closest_t_segment = i;
			closest_point = current_point;
		}
	}

	if ( ret ) {
		*ret = closest_point;
	}

	return closest_t + static_cast< float >( closest_t_segment );
}

float road::get_road_length_with_right_offset( const float& from_t, const float& to_t, const float& right_offset ) {
	const int m = 10;
	float used_from_t = from_t;
	float used_to_t = to_t;

	if ( from_t < 0.f ) {
		used_from_t = 0.f;
	} else if ( from_t > static_cast< float >( segment_count() ) ) {
		used_from_t = static_cast< float >( segment_count() );
	}

	if ( to_t < 0.f ) {
		used_to_t = 0.f;
	} else if ( to_t > static_cast< float >( segment_count() ) ) {
		used_to_t = static_cast< float >( segment_count() );
	}

	if ( used_from_t > used_to_t ) {
		float tmp = used_from_t;
		used_from_t = used_to_t;
		used_to_t = tmp;
	}

	if ( used_from_t == used_to_t ) {
		return 0.f;
	}

	int start_segment = static_cast< int >( std::floor( used_from_t ) );
	int end_segment = static_cast< int >( std::floor( used_to_t ) );

	float start_0_to_1 = used_from_t - static_cast< float >( start_segment );
	float end_0_to_1 = used_to_t - static_cast< float >( end_segment );

	if ( end_segment == segment_count() ) {
		--end_segment;
		end_0_to_1 = 1.f;
	}

	if ( start_segment == end_segment ) {
		glm::vec2 a = start_point;
		if ( start_segment != 0 ) {
			a = bezier_segments[ start_segment - 1 ].end_point;
		}
		const glm::vec2 b = bezier_segments[ start_segment ].start_handle;
		const glm::vec2 c = bezier_segments[ start_segment ].end_handle;
		const glm::vec2 d = bezier_segments[ start_segment ].end_point;

		return get_length_of_bezier_line( a, b, c, d, start_0_to_1, end_0_to_1, m, right_offset );
	} else {
		float ret = 0.f;

		glm::vec2 a;
		glm::vec2 b;
		glm::vec2 c;
		glm::vec2 d;

		{
			if ( start_segment == 0 ) {
				a = start_point;
			} else {
				a = bezier_segments[ start_segment - 1 ].end_point;
			}
			b = bezier_segments[ start_segment ].start_handle;
			c = bezier_segments[ start_segment ].end_handle;
			d = bezier_segments[ start_segment ].end_point;

			ret += get_length_of_bezier_line( a, b, c, d, start_0_to_1, 1.f, m, right_offset );
		}

		for ( int i = start_segment + 1; i < end_segment; ++i ) {
			a = bezier_segments[ i - 1 ].end_point;
			b = bezier_segments[ i ].start_handle;
			c = bezier_segments[ i ].end_handle;
			d = bezier_segments[ i ].end_point;

			ret += get_length_of_bezier_line( a, b, c, d, 0.f, 1.f, m, right_offset );
		}

		{
			a = bezier_segments[ end_segment - 1 ].end_point;
			b = bezier_segments[ end_segment ].start_handle;
			c = bezier_segments[ end_segment ].end_handle;
			d = bezier_segments[ end_segment ].end_point;

			ret += get_length_of_bezier_line( a, b, c, d, 0.f, end_0_to_1, m, right_offset );

			return ret;
		}
	}
}

bool road::is_point_in_road( const glm::vec2& p ) {
	if ( !aabb.is_included( p ) ) {
		return false;
	}

	glm::vec2 closest_p( 0.f, 0.f );

	const float closest_t = get_closest_parameter_to_road( p, &closest_p );
	const glm::vec2 der1 = sample_bezier_derivative_auto( 1, closest_t );
	const glm::vec2 diff = closest_p - p;
	const float dist = glm::length( diff );

	const float side = glm::dot( rot_right( glm::normalize( der1 ) ), glm::normalize( diff ) );

	if ( closest_t == 0 && glm::dot( glm::normalize( der1 ), glm::normalize( diff ) ) > 0 ) {
		// on start of the road, if the diff vector points backwards
		return false;
	}

	if ( closest_t == segment_count() && glm::dot( glm::normalize( der1 ), glm::normalize( diff ) ) < 0 ) {
		// on end of the road, if the diff vector points forwards
		return false;
	}

	if ( side > 0 && dist > left_width ) {
		// left side, and distance outside of left width
		return false;
	}

	if ( side < 0 && dist > right_width ) {
		// right side, and distance outside of right width
		return false;
	}

	return true;
}

void road::split_at_param( const float& t ) {
	if ( static_cast< int >( bezier_segments.size() ) >= 64 ) {
		return;
	}

	const int segment_idx = static_cast< int >( std::floor( t ) );

	if ( segment_idx == segment_count() ) {
		return;
	}

	const float split_t = t - static_cast< float >( segment_idx );

	const float epsilon = 0.001f;
	if ( split_t < epsilon || split_t > 1.f - epsilon ) {
		return;
	}

	glm::vec2 a = start_point;
	if ( segment_idx > 0 ) {
		a = bezier_segments[ segment_idx - 1 ].end_point;
	}
	const glm::vec2 b = bezier_segments[ segment_idx ].start_handle;
	const glm::vec2 c = bezier_segments[ segment_idx ].end_handle;
	const glm::vec2 d = bezier_segments[ segment_idx ].end_point;

	const glm::vec2 c_ab = a + split_t * ( b - a );
	const glm::vec2 c_bc = b + split_t * ( c - b );
	const glm::vec2 c_cd = c + split_t * ( d - c );

	const glm::vec2 c_abc = c_ab + split_t * ( c_bc - c_ab );
	const glm::vec2 c_bcd = c_bc + split_t * ( c_cd - c_bc );

	const glm::vec2 c_abcd = c_abc + split_t * ( c_bcd - c_abc );

	const glm::vec2 sh_1 = c_ab;
	const glm::vec2 eh_1 = c_abc;
	const glm::vec2 ep_1 = c_abcd;

	const glm::vec2 sh_2 = c_bcd;
	const glm::vec2 eh_2 = c_cd;
	const glm::vec2 ep_2 = d;

	bezier_segments.erase( bezier_segments.begin() + segment_idx );
	bezier_segments.insert( bezier_segments.begin() + segment_idx, bezier_segment( sh_1, eh_1, ep_1 ) );
	bezier_segments.insert( bezier_segments.begin() + segment_idx + 1, bezier_segment( sh_2, eh_2, ep_2 ) );

	regenerate_markers();
}

void road::merge_at_marker( marker& in_marker ) {
	if ( in_marker.get_road_connection() != this ) {
		std::cout << "Marker is not connected to the specified road!" << std::endl;
		return;
	}

	marker_id id = in_marker.get_id();

	unsigned int segment_id = 0;
	unsigned int point_id = 0;

	read_marker_id( id, segment_id, point_id );

	if ( segment_id == 0 && point_id <= 1 ) {
		return;
	}

	if ( segment_id == segment_count() - 1 && point_id >= 2 ) {
		return;
	}

	int segment_idx_of_road_point = segment_id;
	if ( point_id == 1 ) {
		segment_idx_of_road_point -= 1;
	}

	const glm::vec2 sh = bezier_segments[ segment_idx_of_road_point ].start_handle;
	const glm::vec2 eh = bezier_segments[ segment_idx_of_road_point + 1 ].end_handle;
	const glm::vec2 ep = bezier_segments[ segment_idx_of_road_point + 1 ].end_point;

	bezier_segments.erase( bezier_segments.begin() + segment_idx_of_road_point + 1 );
	bezier_segments.erase( bezier_segments.begin() + segment_idx_of_road_point );

	if ( deselect_marker_callback ) {
		deselect_marker_callback();
	}
	bezier_segments.insert( bezier_segments.begin() + segment_idx_of_road_point, bezier_segment( sh, eh, ep ) );

	regenerate_markers();
	regenerate_road();
}