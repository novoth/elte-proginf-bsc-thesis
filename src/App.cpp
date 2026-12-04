#include "App.h"

#include <imgui.h>

App::App() {
	camera = new Camera( this );

	//glPolygonMode(GL_FRONT_AND_BACK,GL_LINE);
}

App::~App() {
	delete camera;
}

#pragma region initialization
void App::init_debug_callback() {
	GLint context_flags;
	glGetIntegerv( GL_CONTEXT_FLAGS, &context_flags );
	if ( context_flags & SDL_GL_CONTEXT_DEBUG_FLAG ) {
		glEnable( GL_DEBUG_OUTPUT );
		glEnable( GL_DEBUG_OUTPUT_SYNCHRONOUS );
		glDebugMessageControl( GL_DONT_CARE, GL_DONT_CARE, GL_DEBUG_SEVERITY_NOTIFICATION, 0, nullptr, GL_FALSE );
		glDebugMessageControl( GL_DONT_CARE, GL_DEBUG_TYPE_DEPRECATED_BEHAVIOR, GL_DONT_CARE, 0, nullptr, GL_FALSE );
		glDebugMessageCallback( SDL_GLDebugMessageCallback, nullptr );
	}
}

void App::init_shaders() {
	test_shader = glCreateProgram();
	attach_shader( test_shader, GL_VERTEX_SHADER, "shader/test.vert" );
	attach_shader( test_shader, GL_FRAGMENT_SHADER, "shader/test.frag" );
	link_program( test_shader );

	ground_shader = glCreateProgram();
	attach_shader( ground_shader, GL_VERTEX_SHADER, "shader/test.vert" );
	attach_shader( ground_shader, GL_FRAGMENT_SHADER, "shader/ground.frag" );
	link_program( ground_shader );

	non_lit_ground_sdr_with_local_texturing = glCreateProgram();
	attach_shader( non_lit_ground_sdr_with_local_texturing, GL_VERTEX_SHADER, "shader/2d_road/non_lit_ground_sdr_with_local_textures.vert" );
	attach_shader( non_lit_ground_sdr_with_local_texturing, GL_FRAGMENT_SHADER, "shader/2d_road/non_lit_ground_sdr_with_local_textures.frag" );
	link_program( non_lit_ground_sdr_with_local_texturing );
	
	outline_shader = glCreateProgram();
	attach_shader( outline_shader, GL_VERTEX_SHADER, "shader/2d_road/non_lit_ground_sdr_with_local_textures.vert" );
	attach_shader( outline_shader, GL_FRAGMENT_SHADER, "shader/2d_road/outline.frag" );
	link_program( outline_shader );
	
	debug_shader = glCreateProgram();
	attach_shader( debug_shader, GL_VERTEX_SHADER, "shader/2d_road/non_lit_ground_sdr_with_local_textures.vert" );
	attach_shader( debug_shader, GL_FRAGMENT_SHADER, "shader/debug.frag" );
	link_program( debug_shader );
}

void App::init_textures() {
	glCreateSamplers( 1, &pixel_2d_sampler_id );
	glSamplerParameteri( pixel_2d_sampler_id, GL_TEXTURE_WRAP_S, GL_REPEAT );
	glSamplerParameteri( pixel_2d_sampler_id, GL_TEXTURE_WRAP_T, GL_REPEAT );
	glSamplerParameteri( pixel_2d_sampler_id, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
	glSamplerParameteri( pixel_2d_sampler_id, GL_TEXTURE_MAG_FILTER, GL_NEAREST );

	Img test_img = load_img_from_file( "asset/atlas.png" );
	glCreateTextures( GL_TEXTURE_2D, 1, &test_texture_id );
	glTextureStorage2D( test_texture_id, mip_level_count( test_img ), GL_RGBA8, test_img.width, test_img.height );
	glTextureSubImage2D( test_texture_id, 0, 0, 0, test_img.width, test_img.height, GL_RGBA, GL_UNSIGNED_BYTE, test_img.data() );
	glGenerateTextureMipmap( test_texture_id );

	Img marker_img = load_img_from_file( "asset/marker.png" );
	glCreateTextures( GL_TEXTURE_2D, 1, &marker_texture_id );
	glTextureStorage2D( marker_texture_id, mip_level_count( marker_img ), GL_RGBA8, marker_img.width, marker_img.height );
	glTextureSubImage2D( marker_texture_id, 0, 0, 0, marker_img.width, marker_img.height, GL_RGBA, GL_UNSIGNED_BYTE, marker_img.data() );
	glGenerateTextureMipmap( marker_texture_id );
}

void App::init_geometry() {
	Mesh ground_gpu = {
		std::vector<Vertex>{
			{ glm::vec3( 0.f, 0.f, 0.f ), glm::vec3( 0.f, 1.f, 0.f ), glm::vec2( 0.f, 0.f ) },
			{ glm::vec3( 0.f, 0.f, 1.f ), glm::vec3( 0.f, 1.f, 0.f ), glm::vec2( 0.f, 0.f ) },
			{ glm::vec3( 1.f, 0.f, 0.f ), glm::vec3( 0.f, 1.f, 0.f ), glm::vec2( 0.f, 0.f ) },
			{ glm::vec3( 1.f, 0.f, 1.f ), glm::vec3( 0.f, 1.f, 0.f ), glm::vec2( 0.f, 0.f ) },
		},
		std::vector<GLuint>{
			0, 1, 2,
			2, 1, 3,
		}
	};
	ground = create_obj_from_mesh( ground_gpu );

	Mesh marker_gpu = {
		std::vector<Vertex>{
			{ glm::vec3( 0.f, 0.f, 0.f ), glm::vec3( 0.f, 1.f, 0.f ), glm::vec2( 0.f, 0.f ) },
			{ glm::vec3( 0.f, 0.f, 1.f ), glm::vec3( 0.f, 1.f, 0.f ), glm::vec2( 0.f, 1.f ) },
			{ glm::vec3( 1.f, 0.f, 0.f ), glm::vec3( 0.f, 1.f, 0.f ), glm::vec2( 1.f, 0.f ) },
			{ glm::vec3( 1.f, 0.f, 1.f ), glm::vec3( 0.f, 1.f, 0.f ), glm::vec2( 1.f, 1.f ) },
	},
		std::vector<GLuint>{
			0, 1, 2,
			2, 1, 3,
	}
	};
	marker = create_obj_from_mesh( marker_gpu );
}

bool App::init() {
	init_debug_callback();

	camera->set_view( glm::vec3( 0.f, 5.f, 2.f ), glm::vec3( 0.f, 1.f, 0.f ), glm::vec3( 0.f, 0.f, 0.f ) );

	glClearColor( 0.627f, 0.835f, 0.922f, 1.0f );

	glEnable( GL_CULL_FACE );
	glCullFace( GL_BACK );
	glEnable( GL_DEPTH_TEST );

	init_shaders();
	init_textures();
	init_geometry();

	// tmp road generation
	Road road = Road( generate_road_id() );
	road.set_position( -1, 0, glm::vec2( 0.f, 0.f ) );
	road.add_segment( Bezier_segment( glm::vec2( 0.f, 10.f ), glm::vec2( 10.f, 10.f ), glm::vec2( 10.f, 0.f ) ) );
	road.add_segment( Bezier_segment( glm::vec2( 10.f, -10.f ), glm::vec2( 20.f, -10.f ), glm::vec2( 20.f, 0.f ) ) );
	road.add_segment( Bezier_segment( glm::vec2( 20.f, 10.f ), glm::vec2( 30.f, 10.f ), glm::vec2( 30.f, 0.f ) ) );
	road_segments.push_back( road );
	selected_road = 0;

	tmp_select_road( selected_road );
	tmp_bezier_line = tmp_generate_road_at_res( tmp_road_resolution );

	return true;
}
#pragma endregion

#pragma region cleanup
void App::clean_shaders() {
	glDeleteProgram( test_shader );
	glDeleteProgram( ground_shader );
	glDeleteProgram( non_lit_ground_sdr_with_local_texturing );
	glDeleteProgram( outline_shader );
}

void App::clean_textures() {
	glDeleteSamplers( 1, &pixel_2d_sampler_id );

	glDeleteTextures( 1, &test_texture_id );
}

void App::clean_geometry() {
	clean_ogl_obj( tmp_bezier_line );
	clean_ogl_obj( ground );
}

void App::clean() {
	clean_shaders();
	clean_textures();
	clean_geometry();
}
#pragma endregion

void App::tick() {
	tick_time += tick_dt;

	if ( markers.size() > 2 ) {

		glm::vec2 previous = markers[ 0 ].get_base_pos();
		glm::vec2 current = markers[ 1 ].get_base_pos();
		glm::vec2 next = markers[ 2 ].get_base_pos();

		glm::vec2 incoming = glm::normalize( current - previous );
		glm::vec2 outgoing = glm::normalize( next - current );

		float dot = glm::dot( rot_right( incoming ), outgoing );

		// ha dot product > 0		=> konvex csúcs, vágható
		//std::cout << dot << std::endl;
	}
}

void App::update( const float dt ) {
	tick_accum += dt * tick_rate;
	app_time += dt;
	while ( tick_accum >= tick_dt ) {
		tick();
		tick_accum -= tick_dt;
	}

	camera->update( dt );
	camera_dist = camera->get_dist();
	camera_fov_y_degrees = glm::degrees( camera->get_fov_y() );
	marker_grab_radius = camera_dist * marker_relative_scale * camera_fov_y_degrees / 180.f;
}

#pragma region utility
int App::generate_road_id() {
	return global_road_id++;
}

int App::get_nearest_marker_id( const glm::vec2 nearest_to, const float max_radius ) {
	float min_sqr_dist = max_radius * max_radius;
	int min_id = -1;

	for ( int i = 0; i < markers.size(); ++i ) {
		glm::vec2 marker_ground_pos = markers[ i ].get_ground_pos();
		float x = marker_ground_pos.x + .5f - mouse_ground_intersection.x;
		float y = marker_ground_pos.y + .5f - mouse_ground_intersection.y;

		float sqr_dist = x * x + y * y;

		if ( sqr_dist < min_sqr_dist ) {
			min_id = i;
			min_sqr_dist = sqr_dist;
		}
	}

	return min_id;
}

bool App::load_mouse_ground_pos_into_vector() {
	return ray_hit_ground_plane( camera->get_ray_through_pixel( mouse_pos, window_size ), mouse_ground_intersection );
}
#pragma endregion

void App::tmp_select_road( const int& new_selected_road ) {
	selected_road = new_selected_road;
	if ( new_selected_road == -1 ) {
		markers.clear();
		
		return;
	}

	markers = road_segments[ new_selected_road ].get_road_markers();
	for ( Marker& marker : markers ) {
		marker.set_offset( glm::vec2( -.5f, -.5f ) );
		marker.set_notify_function( [ this ]( Marker_moved_arg arg ) { tmp_marker_moved( arg ); } );
	}
}

void App::tmp_marker_moved( const Marker_moved_arg& arg ) {
	unsigned int segment_id = 0;
	unsigned int point_id = 0;

	read_marker_id( arg.id, segment_id, point_id );

	switch ( point_id ) {
	// start point
	case 0:
		{
			marker_id affected_marker_id = fill_marker_id( 0, 1 );

			for ( Marker& marker : markers ) {
				if ( marker.get_id() == affected_marker_id ) {
					marker.set_base_pos( marker.get_base_pos() + arg.delta, false );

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

			for ( Marker& marker : markers ) {
				if ( marker.get_id() == pivot_marker_id ) {
					pivot_pos = marker.get_base_pos();
				} else if ( marker.get_id() == arg.id ) {
					moved_marker_pos = marker.get_base_pos();
				}
			}

			for ( Marker& marker : markers ) {
				if ( marker.get_id() == affected_marker_id ) {
					glm::vec2 other_handle_diff = ( marker.get_base_pos() - pivot_pos );
					float other_handle_len = sqrt( other_handle_diff.x * other_handle_diff.x + other_handle_diff.y * other_handle_diff.y );

					glm::vec2 diff = glm::normalize( pivot_pos - moved_marker_pos );
					if ( key_modifier != Modifier::shift ) {
						marker.set_base_pos( pivot_pos + diff * glm::length( pivot_pos - moved_marker_pos ), false );
					} else {
						marker.set_base_pos( pivot_pos + diff * other_handle_len, false );
					}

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

			for ( Marker& marker : markers ) {
				if ( marker.get_id() == pivot_marker_id ) {
					pivot_pos = marker.get_base_pos();
				} else if ( marker.get_id() == arg.id ) {
					moved_marker_pos = marker.get_base_pos();
				}
			}

			for ( Marker& marker : markers ) {
				if ( marker.get_id() == affected_marker_id ) {
					glm::vec2 other_handle_diff = ( marker.get_base_pos() - pivot_pos );
					float other_handle_len = sqrt( other_handle_diff.x * other_handle_diff.x + other_handle_diff.y * other_handle_diff.y );

					glm::vec2 diff = glm::normalize( pivot_pos - moved_marker_pos );
					if ( key_modifier != Modifier::shift ) {
						marker.set_base_pos( pivot_pos + diff * glm::length( pivot_pos - moved_marker_pos ), false );
					} else {
						marker.set_base_pos( pivot_pos + diff * other_handle_len, false );
					}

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

			for ( Marker& marker : markers ) {
				if ( marker.get_id() == prev_marker_id || marker.get_id() == next_marker_id ) {
					marker.set_base_pos( marker.get_base_pos() + arg.delta, false );
				}
			}
		}

		break;
	default:
		break;
	}

	if ( selected_road > -1 ) {
		clean_ogl_obj( tmp_bezier_line );
		tmp_bezier_line = tmp_generate_road_at_res( tmp_road_lowres );
	}
}

OGL_obj App::tmp_generate_road_at_res( const float& res ) {
	if ( selected_road == -1 ) {
		return OGL_obj();
	}
	return create_obj_from_mesh( road_segments[ selected_road ].generate_road_mesh( res ) );
}

#pragma region rendering
void App::set_common_uniforms() {
	glm::mat4 view_proj_mtx = camera->get_view_proj_mtx();
	glUniformMatrix4fv( uniform_location( "view_proj" ), 1, GL_FALSE, glm::value_ptr( view_proj_mtx ) );
}

void App::draw_ogl_obj(OGL_obj ogl_obj, const glm::mat4& world_mtx ) {
	++draw_call_count;
	glUniformMatrix4fv( uniform_location( "world" ), 1, GL_FALSE, glm::value_ptr( world_mtx ) );
	glUniformMatrix4fv( uniform_location( "world_i_t" ), 1, GL_FALSE, glm::value_ptr( glm::transpose( glm::inverse( world_mtx ) ) ) );
	glBindVertexArray( ogl_obj.vao_id );
	if ( ogl_obj.is_lines ) {
		line_segments_rendered += ogl_obj.count;
		glDrawElements( GL_LINE_STRIP, ogl_obj.count, GL_UNSIGNED_INT, nullptr );
	} else {
		triangles_rendered += ogl_obj.count / 3;
		glDrawElements( GL_TRIANGLES, ogl_obj.count, GL_UNSIGNED_INT, nullptr );
	}
}

void App::render_ground() {
	glUseProgram( ground_shader );

	set_common_uniforms();

	glm::vec3 ground_quad_transform = camera->get_look_at();
	ground_quad_transform.y = 0.f;
	ground_quad_transform += glm::vec3( -.5f, 0, -.5f ) * ground_size;
	draw_ogl_obj( ground, glm::scale( glm::translate( glm::mat4( 1.f ), ground_quad_transform ), glm::vec3( 1.f, 1.f, 1.f) * ground_size ) );
}

void App::render_all_markers() {
	glUseProgram( non_lit_ground_sdr_with_local_texturing );
	glBindSampler( 0, pixel_2d_sampler_id );

	set_common_uniforms();

	glBindTextureUnit( 0, marker_texture_id );
	glUniform1i( uniform_location( "used_texture" ), 0 );

	float scale = camera_dist * marker_relative_scale * camera_fov_y_degrees / 90.f;

	for ( int i = 0; i < markers.size(); ++i ) {
		if ( i == selected_marker ) { continue; }
		glm::vec2 marker_ground_pos = markers[ i ].get_base_pos() + markers[ i ].get_offset() * scale;
		glm::mat4 current_marker_world_mtx(
			glm::vec4( scale, 0.f, 0.f, 0.f ),
			glm::vec4( 0.f, scale, 0.f, 0.f ),
			glm::vec4( 0.f, 0.f, scale, 0.f ),
			glm::vec4( marker_ground_pos.x, 0.f, marker_ground_pos.y, 1.f )
		);

		draw_ogl_obj( marker, current_marker_world_mtx );
	}
}

void App::render_selected_marker() {
	glUseProgram( outline_shader );
	glBindSampler( 0, pixel_2d_sampler_id );

	set_common_uniforms();

	glBindTextureUnit( 0, marker_texture_id );
	glUniform1i( uniform_location( "used_texture" ), 0 );

	float scale = camera_dist * marker_relative_scale * camera_fov_y_degrees / 90.f;

	glm::vec2 marker_ground_pos = markers[ selected_marker ].get_base_pos() + markers[ selected_marker ].get_offset() * scale;
	glm::mat4 current_marker_world_mtx(
		glm::vec4( scale, 0.f, 0.f, 0.f ),
		glm::vec4( 0.f, scale, 0.f, 0.f ),
		glm::vec4( 0.f, 0.f, scale, 0.f ),
		glm::vec4( marker_ground_pos.x, 0.f, marker_ground_pos.y, 1.f )
	);

	draw_ogl_obj( marker, current_marker_world_mtx );
}

void App::tmp_render_bezier() {
	glUseProgram( test_shader );
	glBindSampler( 0, pixel_2d_sampler_id );

	set_common_uniforms();

	glBindTextureUnit( 0, test_texture_id );
	glUniform1i( uniform_location( "test_texture" ), 0 );

	draw_ogl_obj( tmp_bezier_line, glm::mat4( 1.0f ) );
}

void App::render() {
	glClear( GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT );
	draw_call_count = 0;
	triangles_rendered = 0;
	line_segments_rendered = 0;

	#pragma region render 2d ground
	glDisable( GL_DEPTH_TEST );

	render_ground();
	//render_test();

	tmp_render_bezier();

	render_all_markers();
	if ( selected_marker != -1 ) {
		render_selected_marker();
	}

	glEnable( GL_DEPTH_TEST );
	#pragma endregion

	glBindTextureUnit( 0, 0 );
	glBindSampler( 0, 0 );
	glBindVertexArray( 0 );
	glUseProgram( 0 );
}

void App::render_gui() {
	if ( show_imgui ) {
		//ImGui::ShowDemoWindow();
		//ImGui::ShowStyleEditor();

		ImGui::SetNextWindowPos( ImVec2( 4, 4 ) );
		ImGui::SetNextWindowSizeConstraints( ImVec2( window_size.x - 8, 0 ), ImVec2( window_size.x - 8, window_size.y - 8 ) );
		ImGui::Begin( "Top Bar", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar );

		ImGui::Checkbox( "Info", &show_info_window );
		ImGui::SameLine();
		
		ImGui::Checkbox( "Settings", &show_settings_window );
		//ImGui::SameLine();

		ImGui::End();

		if ( show_settings_window ) {
			render_settings_window();
		}

		if ( show_info_window ) {
			render_info_window();
		}
	}

}

void App::render_settings_window() {
	ImGui::Begin( "Settings", &show_settings_window, ImGuiWindowFlags_AlwaysAutoResize );

	float camera_fov_deg = glm::degrees( camera->get_fov_y() );
	if ( ImGui::SliderFloat( "FOV", &camera_fov_deg, 10.f, 150.f, "%.0f" ) ) {
		camera->set_fov_y( glm::radians( camera_fov_deg ) );
	}

	ImGui::End();
}

void App::render_info_window() {
	ImGui::Begin( "Info ", &show_info_window, ImGuiWindowFlags_AlwaysAutoResize );

	if ( ImGui::CollapsingHeader( "Rendering info" ) ) {

		ImGui::BulletText( "FPS: %.1f", ImGui::GetIO().Framerate );
		ImGui::BulletText( "Draw Calls: %d", draw_call_count);
		ImGui::BulletText( "Triangles: %d", triangles_rendered );
		ImGui::BulletText( "Lines: %d", line_segments_rendered );
	}

	ImGui::Text( "Facing: %c", orientation_char_from_camera_u( camera->u ) );

	ImGui::Separator();

	if ( ImGui::SliderInt( "Selected Road", &selected_road, -1, ( int )road_segments.size() - 1 ) ) {
		selected_marker = -1;
		tmp_select_road( selected_road );
	}
	if ( selected_road != -1 ) {
		ImGui::SeparatorText( "Edit Road" );

		App::render_selected_road_lane_editor_gui();
	}


	ImGui::End();
}

void App::render_selected_road_lane_editor_gui() {
	if ( selected_road < 0 ) {
		return;
	}

	if ( ImGui::CollapsingHeader( "Lanes" ) ) {
		std::vector< Lane >& lanes = road_segments[ selected_road ].lanes;

		bool dirty = false;

		int edit_index = -1;
		int move_from_index = -1;
		int move_to_index = -1;
		int delete_index = -1;


		const int lane_count = static_cast< int >( lanes.size() );

		for ( int i = 0; i < lane_count; ++i ) {
			ImGui::PushID( i );

			const char* label;
			if ( lanes[ i ].name.empty() ) {
				label = "Lane #?";
			} else {
				label = lanes[ i ].name.c_str();
			}

			ImGui::Selectable( label, lane_edited == i, ImGuiSelectableFlags_AllowDoubleClick, ImVec2( 180, 0 ) );
			if ( ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked( ImGuiMouseButton_Left ) ) {
				edit_index = i;
			}

			ImGui::SameLine();

			ImGui::BeginDisabled( i == 0 );
			if ( ImGui::ArrowButton( "move up", ImGuiDir_Up ) ) {
				move_from_index = i;
				move_to_index = i - 1;
			}
			ImGui::EndDisabled();

			ImGui::SameLine();

			ImGui::BeginDisabled( i == lane_count - 1 );
			if ( ImGui::ArrowButton( "move down", ImGuiDir_Down ) ) {
				move_from_index = i;
				move_to_index = i + 1;
			}
			ImGui::EndDisabled();

			ImGui::SameLine();

			ImGui::BeginDisabled( lane_count <= 1 );
			if ( ImGui::Button( "Del" ) ) {
				delete_index = i;
			}
			ImGui::EndDisabled();

			ImGui::PopID();
		}

		if ( move_from_index != -1 ) {
			std::swap( lanes[ move_from_index ], lanes[ move_to_index ] );
			dirty = true;
		} else if ( delete_index != -1 ) {
			lanes.erase( lanes.begin() + delete_index );
			dirty = true;
		}

		ImGui::Separator();

		if ( ImGui::Button( "Add" ) ) {
			lanes.emplace_back();
			dirty = true;
		}

		if ( edit_index != -1 ) {
			lane_edited = edit_index;
			ImGui::OpenPopup( "Edit Lane" );
		}

		bool is_modal_open = true;

		if ( ImGui::BeginPopupModal( "Edit Lane", &is_modal_open, ImGuiWindowFlags_AlwaysAutoResize ) ) {
			if ( lane_edited >= 0 && lane_edited < static_cast< int >( lanes.size() ) ) {
				Lane& lane = lanes[ lane_edited ];

				char lane_name[ 16 ];
				std::snprintf( lane_name, sizeof( lane_name ), "%s", lane.name.c_str() );

				if ( ImGui::InputText( "Name", lane_name, sizeof( lane_name ) ) ) {
					dirty = true;
					lane.name = lane_name;
				}

				int type = static_cast< int >( lane.type );
				if ( ImGui::Combo( "Type", &type, Lane_type_strings, 4 ) ) {
					lane.type = static_cast< Lane_type >( type );
					dirty = true;
				}

				if ( ImGui::SliderFloat( "Width", &lane.width, 0.5f, 3.f, "%.1f", ImGuiSliderFlags_AlwaysClamp ) ) {
					dirty = true;
				}
			} else {
				ImGui::CloseCurrentPopup();	
			}

			ImGui::Separator();

			if ( ImGui::Button( "Close" ) ) {
				ImGui::CloseCurrentPopup();
			}

			ImGui::EndPopup();
		} else {
			lane_edited = -1;
		}

		if ( dirty ) {
			// notify for road regeneration
		}
	}
}
#pragma endregion

#pragma region event handling
void App::keyboard_down( const SDL_KeyboardEvent& event ) {
	camera->keyboard_down( event );
	if ( event.key == SDLK_LCTRL ) {
		key_mod_set( key_modifier, Modifier::ctrl );
	} else if ( event.key == SDLK_LALT ) {
		key_mod_set( key_modifier, Modifier::alt );
	} else if ( event.key == SDLK_LSHIFT ) {
		key_mod_set( key_modifier, Modifier::shift );
	} else if ( event.key == SDLK_F1 ) {
		show_imgui = !show_imgui;
	}
}

void App::keyboard_up( const SDL_KeyboardEvent& event ) {
	camera->keyboard_up( event );
	if ( event.key == SDLK_LCTRL ) {
		key_mod_remove( key_modifier, Modifier::ctrl );
	} else if ( event.key == SDLK_LALT ) {
		key_mod_remove( key_modifier, Modifier::alt );
	} else if ( event.key == SDLK_LSHIFT ) {
		key_mod_remove( key_modifier, Modifier::shift );
	}
}

void App::mouse_down( const SDL_MouseButtonEvent& event ) {
	switch ( key_modifier ) {
	case Modifier::none:
		if ( event.button == SDL_BUTTON_LEFT ) {
			if ( markers.size() == 0 ) { break; }
			if ( load_mouse_ground_pos_into_vector() ) {
				int min_id = get_nearest_marker_id( mouse_ground_intersection, marker_grab_radius );
				selected_marker = min_id;
				if ( min_id == -1 ) { break; }

				mouse_drag_offset = mouse_ground_intersection - markers[ min_id ].get_ground_pos() + markers[ min_id ].get_offset();
				
				if ( selected_marker != -1 ) {
					mouse_dragging = true;
				}
			}
		}
		break;
	case Modifier::ctrl:
		if ( selected_road != -1 ) {
			if ( event.button == SDL_BUTTON_LEFT && load_mouse_ground_pos_into_vector() ) {
				int min_id = get_nearest_marker_id( mouse_ground_intersection, marker_grab_radius );

				if ( min_id != -1 && min_id < markers.size() ) {
					road_segments[ selected_road ].add_segment( Bezier_segment( glm::vec2( 0.f, 10.f ), glm::vec2( 10.f, 10.f ), glm::vec2( 10.f, 0.f ) ) );
				}
			} else if ( event.button == SDL_BUTTON_RIGHT && load_mouse_ground_pos_into_vector() ) {
				int min_id = get_nearest_marker_id( mouse_ground_intersection, marker_grab_radius );

				if ( min_id != -1 && min_id < markers.size() ) {
					road_segments[ selected_road ].remove_segment( road_segments[ selected_road ].segment_count() - 1 );
				}
			}
			tmp_select_road( selected_road );
			tmp_bezier_line = tmp_generate_road_at_res( tmp_road_lowres );
			
			break;
		}
		if ( event.button == SDL_BUTTON_LEFT ) {
			if ( load_mouse_ground_pos_into_vector() ) {
				Marker new_marker;
				new_marker.set_offset( glm::vec2( -.5f, -.5f ) );
				new_marker.set_base_pos( mouse_ground_intersection );
				new_marker.set_notify_function( [ this ]( Marker_moved_arg arg ) { tmp_marker_moved( arg ); } );

				markers.push_back( new_marker );
			}
		}
		else if ( event.button == SDL_BUTTON_RIGHT ) {
			if ( load_mouse_ground_pos_into_vector() ) {
				int min_id = get_nearest_marker_id( mouse_ground_intersection, marker_grab_radius );

				if ( min_id != -1 && min_id < markers.size() ) {
					markers.erase( markers.begin() + min_id );
				}
				selected_marker = -1;
			}
		}
		break;
	case Modifier::ctrl_alt_shift:
		if ( event.button == SDL_BUTTON_RIGHT ) {
			markers.clear();
			selected_marker = -1;
			selected_road = -1;
		}
		break;
	}
}

void App::mouse_up( const SDL_MouseButtonEvent& event ) {
	if ( mouse_dragging ) {
		if ( selected_road != -1 ) {
			tmp_bezier_line = tmp_generate_road_at_res( tmp_road_resolution );
		}
		mouse_dragging = false;
		selected_marker = -1;
		move_affected_markers.clear();
	}
}

void App::mouse_scroll( const SDL_MouseWheelEvent& event ) {
	camera->mouse_scroll( event );
}

void App::mouse_move( const SDL_MouseMotionEvent& event ) {
	mouse_pos.x = event.x;
	mouse_pos.y = event.y;

	camera->mouse_move( event );

	if ( mouse_dragging ) {
		if ( selected_marker == -1 ) {
			mouse_dragging = false;
		} else {
			if ( load_mouse_ground_pos_into_vector() ) {
				markers[ selected_marker ].set_base_pos( mouse_ground_intersection - mouse_drag_offset );
			} else {
				mouse_dragging = false;
				selected_marker = -1;
			}
		}
	}
}

void App::resize( int width, int height ) {
	window_size = glm::vec2( width, height );

	glViewport( 0, 0, width, height );
	camera->set_aspect( (float)width / height );
}

void App::other_event( const SDL_Event& event ) {
	
}
#pragma endregion