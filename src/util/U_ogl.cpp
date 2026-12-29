#include "u_ogl.h"

GLuint attach_shader( const GLuint program_id, GLenum shader_type, const std::filesystem::path& file_name ) {
	// load shader code
	std::string shader_code = "";

	std::ifstream f_stream( file_name );
	if ( !f_stream.is_open() ) {
		SDL_LogMessage( SDL_LOG_CATEGORY_ERROR, SDL_LOG_PRIORITY_ERROR, "Error occured trying to open shader file: %s", file_name.string().c_str() );
		return 1;
	}

	std::string line = "";
	while ( std::getline( f_stream, line ) ) {
		shader_code += line + '\n';
	}

	f_stream.close();

	// attach shader code
	if ( program_id == 0 ) {
		SDL_LogMessage( SDL_LOG_CATEGORY_ERROR, SDL_LOG_PRIORITY_ERROR, "Error occured during shader attachment: program_id was 0." );
		return 1;
	}

	GLuint shader_id = glCreateShader( shader_type );

	const char* source_ptr = shader_code.data();
	GLint source_len = static_cast<GLint>( shader_code.length() );
	
	glShaderSource( shader_id, 1, &source_ptr, &source_len );
	glCompileShader( shader_id );

	GLint result = GL_FALSE;
	glGetShaderiv( shader_id, GL_COMPILE_STATUS, &result );

	int info_len;
	glGetShaderiv( shader_id, GL_INFO_LOG_LENGTH, &info_len );

	if ( result == GL_FALSE || info_len != 0 ) {
		std::string error_msg( info_len, '\0' );
		glGetShaderInfoLog( shader_id, info_len, NULL, error_msg.data() );
		SDL_LogMessage( SDL_LOG_CATEGORY_ERROR, ( result ) ? SDL_LOG_PRIORITY_WARN : SDL_LOG_PRIORITY_ERROR, "Error occured in shader compilation: %s", error_msg.data() );
	}

	glAttachShader( program_id, shader_id );

	return shader_id;
}

void link_program( const GLuint program_id ) {
	glLinkProgram( program_id );

	GLint result = GL_FALSE;
	glGetProgramiv( program_id, GL_LINK_STATUS, &result );

	int info_len;
	glGetProgramiv( program_id, GL_INFO_LOG_LENGTH, &info_len );

	if ( result == GL_FALSE || info_len != 0 ) {
		std::string error_msg( info_len, '\0' );
		glGetProgramInfoLog( program_id, info_len, NULL, error_msg.data() );
		SDL_LogMessage( SDL_LOG_CATEGORY_ERROR, ( result ) ? SDL_LOG_PRIORITY_WARN : SDL_LOG_PRIORITY_ERROR, "Error occured in shader program linking: %s", error_msg.data() );
	}

	GLint attached_shaders = 0;
	glGetProgramiv( program_id, GL_ATTACHED_SHADERS, &attached_shaders );
	std::vector<GLuint> shaders( attached_shaders );

	glGetAttachedShaders( program_id, attached_shaders, nullptr, shaders.data() );
	for ( GLuint shader : shaders ) {
		glDeleteShader( shader );
	}
}

ogl_obj create_obj_from_mesh( const mesh& in_mesh ) {
	ogl_obj gpu_obj = { 0 };

	glCreateBuffers( 1, &gpu_obj.vbo_id );
	glNamedBufferData( gpu_obj.vbo_id, in_mesh.vertices.size() * sizeof(vertex), in_mesh.vertices.data(), GL_STATIC_DRAW );

	glCreateBuffers( 1, &gpu_obj.ibo_id );
	glNamedBufferData( gpu_obj.ibo_id, in_mesh.indices.size() * sizeof(GLuint), in_mesh.indices.data(), GL_STATIC_DRAW );

	gpu_obj.count = static_cast<GLsizei>( in_mesh.indices.size() );

	glCreateVertexArrays( 1, &gpu_obj.vao_id );
	glVertexArrayVertexBuffer( gpu_obj.vao_id, 0, gpu_obj.vbo_id, 0, sizeof(vertex) );

	// glvertexArrayAttribFormat( gpu_obj.vao_id, attrib_index, size (float count), type: GL_FLOAT, normalized: GL_FALSE, stride bytes: offsetof(vertex, pos) );
	// vertex.pos
	glEnableVertexArrayAttrib( gpu_obj.vao_id, 0 );
	glVertexArrayAttribBinding( gpu_obj.vao_id, 0, 0 );
	glVertexArrayAttribFormat( gpu_obj.vao_id, 0, 3, GL_FALSE, GL_FALSE, offsetof(vertex, pos) );

	// vertex.normal
	glEnableVertexArrayAttrib( gpu_obj.vao_id, 1 );
	glVertexArrayAttribBinding( gpu_obj.vao_id, 1, 0 );
	glVertexArrayAttribFormat( gpu_obj.vao_id, 1, 3, GL_FLOAT, GL_FALSE, offsetof(vertex, normal) );

	// vertex.uv
	glEnableVertexArrayAttrib( gpu_obj.vao_id, 2 );
	glVertexArrayAttribBinding( gpu_obj.vao_id, 2, 0 );
	glVertexArrayAttribFormat( gpu_obj.vao_id, 2, 2, GL_FLOAT, GL_FALSE, offsetof(vertex, uv) );

	// vertex.tex_id
	glEnableVertexArrayAttrib( gpu_obj.vao_id, 3 );
	glVertexArrayAttribBinding( gpu_obj.vao_id, 3, 0 );
	glVertexArrayAttribFormat( gpu_obj.vao_id, 3, 1, GL_FLOAT, GL_FALSE, offsetof(vertex, tex_id) );

	glVertexArrayElementBuffer( gpu_obj.vao_id, gpu_obj.ibo_id );

	gpu_obj.is_lines = in_mesh.is_lines;

	return gpu_obj;
}

void clean_ogl_obj( ogl_obj& in_ogl_obj ) {
	glDeleteBuffers( 1, &in_ogl_obj.ibo_id );
	glDeleteBuffers( 1, &in_ogl_obj.vbo_id );
	glDeleteVertexArrays( 1, &in_ogl_obj.vao_id );
	in_ogl_obj.ibo_id = 0;
	in_ogl_obj.vbo_id = 0;
	in_ogl_obj.vao_id = 0;
}

GLint uniform_location(const GLchar* uniform_name) {
	GLint prog;
	glGetIntegerv( GL_CURRENT_PROGRAM, &prog );
	if ( prog == 0 ) {
		glDebugMessageInsert( GL_DEBUG_SOURCE_APPLICATION, GL_DEBUG_TYPE_ERROR, 0, GL_DEBUG_SEVERITY_HIGH, -1, "Trying to get uniform location, program was 0." );
		return -1;
	}
	return glGetUniformLocation( prog, uniform_name );
}

GLsizei mip_level_count( const img& in_img ) {
	GLsizei target_lvl = 1;
	unsigned int idx = std::max( in_img.width, in_img.height );
	while ( idx >>= 1 ) {
		++target_lvl;
	}
	return target_lvl;
}

img load_img_from_file( const std::filesystem::path& file_name ) {
	img current_img;

	std::unique_ptr<SDL_Surface, decltype( &SDL_DestroySurface )> loaded_img( IMG_Load( file_name.string().c_str() ), SDL_DestroySurface );
	if ( !loaded_img ) {
		SDL_LogMessage( SDL_LOG_CATEGORY_ERROR, SDL_LOG_PRIORITY_ERROR, "Error occured when loading file: %s", file_name.string().c_str() );
		return current_img;
	}

	SDL_PixelFormat format = SDL_PIXELFORMAT_RGBA8888;
#if SDL_BYTEORDER == SDL_LIL_ENDIAN
	format = SDL_PIXELFORMAT_ABGR8888;
#endif

	std::unique_ptr<SDL_Surface, decltype( &SDL_DestroySurface )> formatted_surface( SDL_ConvertSurface( loaded_img.get(), format ), SDL_DestroySurface );
	if ( !formatted_surface ) {
		SDL_LogMessage( SDL_LOG_CATEGORY_ERROR, SDL_LOG_PRIORITY_ERROR, "Error occured when formatting image" );
		return current_img;
	}

	current_img.assign( reinterpret_cast<glm::uint32*>( formatted_surface->pixels ), formatted_surface->w, formatted_surface->h );

	return current_img;
}

char orientation_char_from_camera_u( const float camera_u ) {
	int i = ( int )( glm::round( glm::degrees( camera_u ) / 90.f ) + 2 );

	switch ( i ) {
	case 0:
	case 4: return 'W';
	case 1: return 'N';
	case 2: return 'E';
	case 3: return 'S';
	default: return '$';
	}
}

bool ray_hit_plane( const ray& in_ray, const glm::vec3 plane_point, const glm::vec3 plane_u, const glm::vec3 plane_v, ray_intersection& intersection ) {
	glm::mat3 a( -in_ray.direction, plane_u, plane_v );
	glm::vec3 b( in_ray.origin - plane_point );

	if ( fabsf( glm::determinant( a ) ) < 0.001f ) { return false; }
	glm::vec3 x = glm::inverse( a ) * b;

	intersection.t = x.x;
	intersection.u = x.y;
	intersection.v = x.z;

	return x.x >= 0;
}

bool ray_hit_ground_plane( const ray& in_ray, glm::vec2& position ) {
	// ray.origin + ray.direction * t = ( 0.f, 0.f, 0.f ) + u * ( 1.f, 0.f, 0.f ) + v * ( 0.f, 0.f, 1.f )
	// t * ray.direction - u * ( 1.f, 0.f, 0.f ) - v * ( 0.f, 0.f, 1.f ) = - ray.origin
	//
	// [ -ray.direction.x, 1.f, 0.f ]   [ t ]   [ -ray.origin.x ]
	// [ -ray.direction.y, 0.f, 0.f ] * [ u ] = [ -ray.origin.y ]
	// [ -ray.direction.z, 0.f, 1.f ]   [ v ]   [ -ray.origin.z ]
	//
	// -> ray.origin.y + ray.direction.y * t = 0			<=> t = - ray.origin.y / ray.direction.y
	// => -ray.direction.x * t + u = -ray.origin.x			<=> u = -ray.origin.x + t * ray.direction.x
	// => -ray.direction.z * t + v = -ray.origin.z			<=> v = -ray.origin.z + t * ray.direction.z
	
	const float t = -in_ray.origin.y / in_ray.direction.y;
	const float u = -in_ray.origin.x + t * in_ray.direction.x;
	const float v = -in_ray.origin.z + t * in_ray.direction.z;
	const glm::vec3 intersection_pos = in_ray.origin + t * in_ray.direction;

	if ( t >= 0 ) {
		position.x = intersection_pos.x;
		position.y = intersection_pos.z;

		return true;
	} else {
		return false;
	}
}

glm::vec2 bezier( const glm::vec2& a, const glm::vec2& b, const glm::vec2& c, const glm::vec2& d, const float t ) {
	const float t1 = t;
	const float t2 = t1 * t1;
	const float t3 = t2 * t1;

	const glm::vec2 a3 = s_mult( 3.f, a );
	const glm::vec2 b3 = s_mult( 3.f, b );
	const glm::vec2 b6 = s_mult( 6.f, b );
	const glm::vec2 c3 = s_mult( 3.f, c );

	const glm::vec2 ret = s_mult( t3, d - c3 + b3 - a ) + s_mult( t2, c3 - b6 + a3 ) + s_mult( t1, b3 - a3 ) + a;

	return ret;
}

glm::vec2 bezier_1der( const glm::vec2& a, const glm::vec2& b, const glm::vec2& c, const glm::vec2& d, const float t ) {
	const float t1 = t;
	const float t2 = t1 * t1;

	const glm::vec2 a3 = s_mult( 3.f, a );
	const glm::vec2 b3 = s_mult( 3.f, b );
	const glm::vec2 b6 = s_mult( 6.f, b );
	const glm::vec2 c3 = s_mult( 3.f, c );

	const glm::vec2 ret = s_mult( 3.f * t2, d - c3 + b3 - a ) + s_mult( 2.f * t1, c3 - b6 + a3 ) + b3 - a3;

	return ret;
}

glm::vec2 bezier_2der( const glm::vec2& a, const glm::vec2& b, const glm::vec2& c, const glm::vec2& d, const float t ) {
	const float t1 = t;

	const glm::vec2 a3 = s_mult( 3.f, a );
	const glm::vec2 b3 = s_mult( 3.f, b );
	const glm::vec2 b6 = s_mult( 6.f, b );
	const glm::vec2 c3 = s_mult( 3.f, c );

	const glm::vec2 ret = s_mult( 6.f * t1, d - c3 + b3 - a ) + s_mult( 2.f, c3 - b6 + a3 );

	return ret;
}

/// <summary>
/// </summary>
/// <returns>metric for finding closest bezier parameter to point</returns>
float metric( const glm::vec2& a, const glm::vec2& b, const glm::vec2& c, const glm::vec2& d, const glm::vec2& p, const float& t ) {
	return glm::dot( bezier( a, b, c, d, t ) - p, bezier_1der( a, b, c, d, t ) );
}

float closest_bezier_param_to_point( const glm::vec2& a, const glm::vec2& b, const glm::vec2& c, const glm::vec2& d, const glm::vec2& p, glm::vec2* closest_pos ) {
	//
	//  B(t) = t^3  * ( d - 3c + 3b - a ) + t^2 * ( 3c - 6b + 3a ) + t * ( 3b - 3a ) + a
	// B'(t) = 3t^2 * ( d - 3c + 3b - a ) + 2t  * ( 3c - 6b + 3a ) + 3b - 3a
	// B"(t) = 6t   * ( d - 3c + 3b - a ) + 2   * ( 3c - 6b + 3a )
	// 
	// minimalize sqr distance of B(t) - P
	//  S(t) = ( B(t).x - P.x )^2 + ( B(t).y - P.y )^2
	// S'(t) = 2 * ( B(t).x - P.x ) * B'(t).x + 2 * ( B(t).y - P.y ) * B'(t).y = 0
	// <=> ( B(t).x - P.x ) * B'(t).x + ( B(t).y - P.y ) * B'(t).y = 0
	// <=> dot( B(t) - P, B'(t) ) = 0
	// <=> B(t) - P merőleges B'(t)-re
	// 
	// harmadfokú egyenlet-megoldó t-re?
	//

	const int sample_t_count = 10;

	std::vector< float > hits = {};
	hits.push_back( 0.f );
	hits.push_back( 1.f );
	std::vector< glm::vec2 > intervals;

	float last_t = 0.f;
	float last_m = 0.f;
	for ( float i = 0; i <= sample_t_count; ++i ) {
		const float t = static_cast< float >( i ) / static_cast< float >( sample_t_count );
		const float m = metric( a, b, c, d, p, t );
		
		if ( std::abs( m ) < 0.00001 ) {
			hits.push_back( t );
		}
		
		if ( ( m > 0.f && last_m < 0.f ) || ( m < 0.f && last_m > 0.f ) ) {
			intervals.push_back( glm::vec2( last_t, t ) );
		}

		last_t = t;
		last_m = m;
	}

	for ( glm::vec2& interval : intervals ) {
		for ( int i = 0; i < 15; ++i ) {
			const float end_m = metric( a, b, c, d, p, interval.y );
			const float middle_t = ( interval.x + interval.y ) / 2.f;
			const float middle_m = metric( a, b, c, d, p, middle_t );

			if ( std::abs( middle_m ) < 0.001 ) {
				hits.push_back( middle_t );
				break;
			}
		
			if ( ( end_m < 0.f && middle_m > 0.f ) || ( end_m > 0.f && middle_m < 0.f ) ) {
				interval.x = middle_t;
			} else {
				interval.y = middle_t;
			}

			if ( i == 14 ) {
				hits.push_back( ( interval.x + interval.y ) / 2.f );
			}
		}
	}

	float min_sqr_dist = -1.f;
	float min_hit = -1.f;
	for ( const float& hit : hits ) {
		const glm::vec2 b_point = bezier( a, b, c, d, hit );
		const glm::vec2 diff = p - b_point;
		const float sqr_dist = glm::dot( diff, diff );
		if ( min_sqr_dist == -1.f || sqr_dist < min_sqr_dist ) {
			min_sqr_dist = sqr_dist;
			min_hit = hit;

			if ( closest_pos != nullptr ) {
				*closest_pos = b_point;
			}
		}
	}

	return min_hit;
}

float get_bezier_signed_curve_radius( const glm::vec2& a, const glm::vec2& b, const glm::vec2& c, const glm::vec2& d, const float t ) {
	glm::vec2 der1 = bezier_1der( a, b, c, d, t );
	glm::vec2 der2 = bezier_2der( a, b, c, d, t );

	float der1_sqr_len = glm::dot( der1, der1 );
	float cross = der1.x * der2.y - der1.y * der2.x;

	if ( std::abs( cross ) < 0.0001f ) {
		return std::numeric_limits<float>::infinity();
	}

	return std::pow( der1_sqr_len, 1.5f ) / cross;
}

glm::vec2 rot_right( const glm::vec2& v ) {
	return glm::vec2( v.y, -v.x );
}

glm::vec2 s_mult( const float& s, const glm::vec2& v ) {
	return glm::vec2( v.x * s, v.y * s );
}

glm::vec2 lerp_vec2( const glm::vec2 point_a, const glm::vec2 point_b, const float t ) {
	return glm::vec2( point_a.x * ( 1.f - t ) + point_b.x * t, point_a.y * ( 1.f - t ) + point_b.y * t );
}

marker_id fill_marker_id( const unsigned int& segment_id, const unsigned int& point_id ) {
	// marker_id currently 8 bits
	// ######  ##
	//         ^^ point id in bezier segment  01->start_handle, 10->end_handle, 11->end_point [ 00->start point ]
	// ^^^^^^ segment_id: 6 bits: max 64 bezier segments per road

	if ( point_id > 3 || segment_id > 63 ) {
		std::stringstream s;
		s << "marker id out of range!\n(point_id: " << point_id << ", segment_id: " << segment_id << ")";
		throw std::exception( s.str().c_str() );
	}

	marker_id ret =  point_id + ( segment_id << 2 );

	return ret;
}

void read_marker_id( const marker_id& id, unsigned int& segment_id, unsigned int& point_id ) {
	point_id = id % 4;
	segment_id = id >> 2;
}

bool triangle_contains_point( const glm::vec2& a, const glm::vec2& b, const glm::vec2& c, const glm::vec2& point ) {
	// p = l1*a + l2*b + l3*c
	// 
	// |	p.x = (l1*a).x + (l2*b).x + (l3*c).x
	// |	p.x = (l1*a).x + (l2*b).x + (l3*c).x
	// |	1 = l1 + l2 + l3
	// 
	// [ a.x  b.x  c.x ]   [ l1 ]   [ p.x ]
	// [ a.y  b.y  c.y ] * [ l2 ] = [ p.y ]
	// [  1    1    1  ]   [ l3 ]   [  1  ]
	
	/*glm::mat3 m(
		a.x, b.x, c.x,
		a.y, b.y, c.y,
		1.f, 1.f, 1.f
	);
	glm::vec3 p( point.x, point.y, 1.f );

	glm::vec3 l123 = p * glm::inverse( m );
	return l123.x > 0 && l123.y > 0 && l123.z > 0;*/

	float dot1 = glm::dot( rot_right( c - b ), point - b );
	float dot2 = glm::dot( rot_right( a - c ), point - c );
	float dot3 = glm::dot( rot_right( b - a ), point - a );

	bool has_neg = ( dot1 < 0 ) || ( dot2 < 0 ) || ( dot3 < 0 );
	bool has_pos = ( dot1 > 0 ) || ( dot2 > 0 ) || ( dot3 > 0 );

	return !( has_neg && has_pos );
}

bool is_convex_triangle( const glm::vec2& prev, const glm::vec2& current, const glm::vec2& next ) {
	glm::vec2 in_edge = current - prev;
	glm::vec2 out_edge = next - current;

	return glm::dot( rot_right( in_edge ), out_edge ) > 0;
}

template <typename T>
int safe_index_vector( const std::vector< T >& vector, int idx ) {
	if ( vector.empty() ) {
		throw std::exception( "Empty vector on safe indexing!" );
	}

	while ( idx < 0 ) {
		idx += vector.size();
	}

	while ( idx >= vector.size() ) {
		idx -= vector.size();
	}

	return idx;
}

std::vector< GLuint > triangulate_road( const int& left_point_count, const int& offset ) {
	// first is right, then left
	std::vector< GLuint > ret_vector = {};

	for ( int i = 1; i < left_point_count; ++i ) {
		// 2i -> right point of pair
		// 2i + 1 -> left point of pair

		ret_vector.push_back( static_cast< GLuint >( offset + 2 * ( i - 1 ) ) );
		ret_vector.push_back( static_cast< GLuint >( offset + 2 * ( i ) ) );
		ret_vector.push_back( static_cast< GLuint >( offset + 2 * ( i - 1 ) + 1 ) );

		ret_vector.push_back( static_cast< GLuint >( offset + 2 * ( i - 1 ) + 1 ) );
		ret_vector.push_back( static_cast< GLuint >( offset + 2 * ( i ) ) );
		ret_vector.push_back( static_cast< GLuint >( offset + 2 * ( i ) + 1 ) );
	}

	return ret_vector;
}

glm::vec3 vec2_to_vec3_y0( const glm::vec2& vec ) {
	return glm::vec3( vec.x, 0.f, vec.y );
}

std::vector< glm::vec2 > get_linestrip_self_intersections( const std::vector< glm::vec2 >& linestrip, const int& max ) {
	return get_multi_linestrips_intersections( { linestrip }, max );
}

std::vector< glm::vec2 > get_multi_linestrips_intersections( const std::vector< std::vector< glm::vec2 > >& combined_linestrips_list, const int& max ) {
	const float e = 0.0001f;

	int segment_reserve_c = 0;
	for ( const std::vector< glm::vec2 >& linestrip : combined_linestrips_list ) {
		segment_reserve_c += static_cast< int >( linestrip.size() ) - 1;
	}

	std::vector< vec_pair > segments = {};
	segments.reserve( segment_reserve_c );

	std::vector< vec_pair* > open_pairs = {};

	std::set< vec_pair*, sort_by_start > start_segments = {};
	std::set< vec_pair*, sort_by_end > end_segments = {};

	std::vector< glm::vec2 > intersections = {};
	
	int global_id = 0;
	for ( const std::vector< glm::vec2 >& current_linestrip : combined_linestrips_list ) {
		for ( int i = 1; i < static_cast< int >( current_linestrip.size() ); ++i ) {
			segments.emplace_back( global_id, current_linestrip[ i - 1 ], current_linestrip[ i ] );

			vec_pair* pair_pointer = &segments.back();

			start_segments.insert( pair_pointer );
			end_segments.insert( pair_pointer );

			++global_id;
		}
	}
	
	while ( !start_segments.empty() || !end_segments.empty() ) {
		
		bool is_start_first = end_segments.empty() || ( !start_segments.empty() && ( *start_segments.begin() )->start.x <= ( *end_segments.begin() )->end.x );

		if ( is_start_first ) {
			vec_pair* current = *start_segments.begin();
			start_segments.erase( start_segments.begin() );

			for ( vec_pair* pair : open_pairs ) {
				if ( pair->id == current->id ) {
					continue;
				}

				glm::vec2 tu = get_intersection_t_u_from( *pair, *current );
				
				if ( tu.x > e && tu.x < 1.f - e && tu.y > e && tu.y < 1.f - e ) {
					glm::vec2 intersection = pair->start + s_mult( tu.x, pair->end - pair->start );

					intersections.push_back( intersection );
				}

				if ( static_cast< int >( intersections.size() ) >= max ) {
					return intersections;
				}
			}

			open_pairs.push_back( current );
		} else {
			vec_pair* current = *end_segments.begin();
			end_segments.erase( end_segments.begin() );

			std::vector< vec_pair* >::iterator now_closed_pair = std::find( open_pairs.begin(), open_pairs.end(), current );

			if ( now_closed_pair != open_pairs.end() ) {
				open_pairs.erase( now_closed_pair );
			}
		}
	}

	return intersections;
}

glm::vec2 get_intersection_t_u_from( const vec_pair& a, const vec_pair& b ) {
	// I = a.start + ( a.end - a.start ) * t

	// ac - c - a
	// t = cross( ac, cd ) / cross( ab, cd )
	// u = -cross( ab, ac ) / cross( ab, cd )

	glm::vec2 ac = b.start - a.start;
	glm::vec2 ab = a.end - a.start;
	glm::vec2 cd = b.end - b.start;

	float cross_ac_cd = cross_2d( ac, cd );
	float cross_ab_ac = cross_2d( ab, ac );
	float cross_ab_cd = cross_2d( ab, cd );

	if ( std::abs( cross_ab_cd ) > 0.00001f * glm::length( ab ) * glm::length( cd ) ) {
		return glm::vec2( cross_ac_cd / cross_ab_cd, -cross_ab_ac / cross_ab_cd );
	} else {
		return glm::vec2( -1.f, -1.f );
	}
}

float cross_2d( const glm::vec2& a, const glm::vec2& b ) {
	return a.x * b.y - a.y * b.x;
}

std::string vec3_to_string( const glm::vec3& vec ) {
	std::stringstream ss;
	ss << "( " << vec.x << ", " << vec.y << ", " << vec.z << " )";
	return ss.str().c_str();
}

std::string vec2_to_string( const glm::vec2& vec ) {
	std::stringstream ss;
	ss << "( " << vec.x << ", " << vec.y << " )";
	return ss.str().c_str();
}

float get_length_of_bezier_line( const glm::vec2& a, const glm::vec2& b, const glm::vec2& c, const glm::vec2& d, const float& t0, const float& t1, const int& m ) {
	//
	// integral_t0_t1( || B'(t) ||2 dt )
	// 
	// x_0 = t0
	// x_m = t1
	// 
	// h = ( t1 - t0 ) / m
	// 
	// x_k+1 = x_k + h
	// 
	// numerikus integrálás összetett trapézzal
	// T_m(B') = ( t1 - t0 ) / ( 2m ) * ( B'(x_0) + 2sum_k:1_k:m-1( B'(x_k) ) + B'(x_m) )
	//

	const float h = ( t1 - t0 ) / static_cast< float >( m );

	float t_m = 0.f;
	t_m += glm::length( bezier_1der( a, b, c, d, t0 ) );
	t_m += glm::length( bezier_1der( a, b, c, d, t1 ) );

	for ( int k = 1; k <= m - 1; ++k ) {
		float x_k = t0 + k * h;

		t_m += 2.f * glm::length( bezier_1der( a, b, c, d, x_k ) );
	}

	return h / 2.f * t_m;
}

#pragma region modifier functions
constexpr modifier operator&( modifier a, modifier b ){
	return static_cast<modifier>( static_cast<unsigned char>( a ) & static_cast<unsigned char>( b ) );
}

constexpr modifier operator^( modifier a, modifier b ){
	return static_cast<modifier>( static_cast<unsigned char>( a ) ^ static_cast<unsigned char>( b ) );
}

constexpr modifier operator|( modifier a, modifier b ){
	return static_cast<modifier>( static_cast<unsigned char>( a ) | static_cast<unsigned char>( b ) );
}

constexpr modifier operator~( modifier a ){
	return static_cast<modifier>( ~static_cast<unsigned char>( a ) );
}

bool key_mod_used( modifier current_mod, modifier check ) {
	return static_cast<unsigned char>( current_mod & check ) != 0;
}

void key_mod_set( modifier& current_mod, modifier to_set ) {
	current_mod = current_mod | to_set;
}

void key_mod_remove( modifier& current_mod, modifier to_remove ) {
	current_mod = current_mod & ~ to_remove;
}

void key_mod_toggle( modifier& current_mod, modifier to_remove ) {
	current_mod = current_mod ^ to_remove;
}
#pragma endregion