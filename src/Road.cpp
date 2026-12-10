#include "road.h"

road::road( int in_id ) {
	id = in_id;
	my_aabb = axis_aligned_bounding_box();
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
					current_marker.set_base_pos( pivot_pos + diff * glm::length( pivot_pos - moved_marker_pos ), false );
	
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
					current_marker.set_base_pos( pivot_pos + diff * glm::length( pivot_pos - moved_marker_pos ), false );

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
	start_m.set_id( fill_marker_id( 0, 0 ) );
	return_markers.push_back( start_m );

	for ( int i = 0; i < bezier_segments.size(); ++i ) {
		marker start_handle_m( this, &bezier_segments[ i ].start_handle, [ this ]( marker_moved_arg arg ) { marker_moved_callback( arg ); } );
		start_handle_m.set_id( fill_marker_id( i, 1 ) );
		return_markers.push_back(start_handle_m);

		marker end_handle_m( this, &bezier_segments[ i ].end_handle, [ this ]( marker_moved_arg arg ) { marker_moved_callback( arg ); } );
		end_handle_m.set_id( fill_marker_id( i, 2 ) );
		return_markers.push_back(end_handle_m);

		marker end_point_m( this, &bezier_segments[ i ].end_point, [ this ]( marker_moved_arg arg ) { marker_moved_callback( arg ); } );
		end_point_m.set_id( fill_marker_id( i, 3 ) );
		return_markers.push_back(end_point_m);
	}

	return return_markers;
}

void road::set_position( const int segment_idx, const int point_inside_segment, const glm::vec2 new_pos ) {
	if ( segment_idx == -1 ) {
		start_point = new_pos;
	}
}

void road::draw_quad_into_line_mesh( std::vector< GLuint >& indices, std::vector< vertex >& vertices, const glm::vec2& point_a, const glm::vec2& point_b, const glm::vec2& point_c, const glm::vec2& point_d, const glm::vec3& color ) {
	if ( !vertices.empty() ) {
		vertex last = vertices.back();
		last.normal = glm::vec3( 0.f, 0.f, 0.f );
		indices.push_back( ( GLuint )vertices.size() );
		vertices.push_back( last );
	}

	vertex a;
	a.pos = vec2_to_vec3_y0( point_a );
	a.normal = glm::vec3( 0.f, 0.f, 0.f );

	indices.push_back( ( GLuint )vertices.size() );
	vertices.push_back( a );

	a.normal = color;
	indices.push_back( ( GLuint )vertices.size() );
	vertices.push_back( a );

	vertex b;
	b.pos = vec2_to_vec3_y0( point_b );
	b.normal = color;

	indices.push_back( ( GLuint )vertices.size() );
	vertices.push_back( b );

	vertex c;
	c.pos = vec2_to_vec3_y0( point_c );
	c.normal = color;

	indices.push_back( ( GLuint )vertices.size() );
	vertices.push_back( c );

	vertex d;
	d.pos = vec2_to_vec3_y0( point_d );
	d.normal = color;

	indices.push_back( ( GLuint )vertices.size() );
	vertices.push_back( d );

	a.normal = color;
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

	my_aabb.invalidate();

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

		glm::vec2 new_left = p.pos - right_width * p.right;
		glm::vec2 new_right = p.pos + left_width * p.right;

		right_points.push_back( new_right );
		left_points.push_back( new_left );

		my_aabb.include( new_right );
		my_aabb.include( new_left );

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
		draw_quad_into_line_mesh( indices, vertices, my_aabb.x_min_y_min(), my_aabb.x_min_y_max(), my_aabb.x_max_y_max(), my_aabb.x_max_y_min(), aabb_outline_color );

		vertex last_vtx = vertices.back();
		last_vtx.normal = glm::vec3( 0.f, 0.f, 0.f );
		indices.push_back( ( GLuint )vertices.size() );
		vertices.push_back( last_vtx );

		vertex fst_vtx = vertices.back();
		fst_vtx.pos = vec2_to_vec3_y0( right_points[ 0 ] );
		fst_vtx.normal = glm::vec3( 0.f, 0.f, 0.f );
		indices.push_back( ( GLuint )vertices.size() );
		vertices.push_back( fst_vtx );

		const int size = static_cast< int >( road_points.size() );
		for ( int i = 0; i < size; ++i ) {
			vertex v;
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
			vertex v;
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
			vertex v;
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
		stored_uv = glm::vec2( -1.f, -1.f );
		float cummulative_width = 0.f;
		int lane_indices_offset = 0;
		for ( const lane& merged_lane : local_merged_lanes ) {
			switch ( merged_lane.type ) {
				case lane_type::ROAD:
					stored_uv = glm::vec2( 0.f, 0.f );
					break;
				case lane_type::PAVEMENT:
					stored_uv = glm::vec2( 1.f, 0.f );
					break;
				case lane_type::BIKE:
					stored_uv = glm::vec2( 0.f, 1.f );
					break;
				case lane_type::GRASS:
					stored_uv = glm::vec2( 1.f, 1.f );
					break;
			}

			int i = 0;
			for ( const road_point& p : road_points ) {
				vertex right;
				right.pos = vec2_to_vec3_y0( left_points[ i ] + cummulative_width * p.right );
				if ( merged_lane.raised ) {
					right.pos.y = 0.15f;
				}
				right.uv = stored_uv;
				right.normal = glm::vec3( 1.f, 0.f, 1.f );
				if ( !p.allowed ) {
					right.uv = glm::vec2( -1.0f, 0.0f );
				}
				vertices.push_back( right );

				vertex left;
				left.pos = vec2_to_vec3_y0( left_points[ i ] + ( cummulative_width + merged_lane.width ) * p.right );
				if ( merged_lane.raised ) {
					left.pos.y = 0.15f;
				}
				left.uv = stored_uv;
				left.normal = glm::vec3( 1.f, 0.f, 1.f );
				if ( !p.allowed ) {
					left.uv = glm::vec2( -1.0f, 0.0f );
				}
				vertices.push_back( left );

				++i;
			}

			std::vector< GLuint > current_merged_lane_indices = triangulate_road( static_cast< int >( road_points.size() ), lane_indices_offset );
			indices.insert( indices.end(), current_merged_lane_indices.begin(), current_merged_lane_indices.end() );

			cummulative_width += merged_lane.width;
			lane_indices_offset = static_cast< int >( vertices.size() );
		}
	}

	ret_mesh.vertices = vertices;
	ret_mesh.indices = indices;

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
			const glm::vec2 extend_dir( 5.f, 0.f );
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
		left_offset = get_width();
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

			left_offset = get_width() - cummulative_width;
			return;
		} else {
			cummulative_width += current_lane.width;
		}

		++i;
	}

	throw std::exception( "How did we get here?" );
}

float road::get_closest_parameter_to_road( const glm::vec2& p, glm::vec2* ret ) {
	float min_sqr_dist = -1.f;
	float closest_t = -1.f;
	glm::vec2 closest_point;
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
			closest_point = current_point;
		}
	}

	*ret = closest_point;

	return closest_t;
}