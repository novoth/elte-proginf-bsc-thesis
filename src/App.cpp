#include "App.h"

#include <imgui.h>

App::App() {
	camera = new Camera( this );

	//glPolygonMode(GL_FRONT_AND_BACK,GL_LINE);

	tmp_closest_marker = Marker( nullptr, nullptr );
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

	Mesh marker_mesh = {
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
	marker_gpu = create_obj_from_mesh( marker_mesh );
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
	road.deselect_marker_callback = [ this ]() { deselect_marker(); };
	road.set_position( -1, 0, glm::vec2( 0.f, 0.f ) );
	road.extend_segment();
	road_segments.push_back( road );
	selected_road = 0;

	road_segments[ selected_road ].regenerate_local_merged_lanes();
	road_segments[ selected_road ].offset_setting = 0;
	road_segments[ selected_road ].offset_setting_changed();
	road_segments[ selected_road ].regenerate_road();
	road_segments[ selected_road ].regenerate_markers();

	tmp_select_road( selected_road );

	tmp_closest_marker = Marker();
	tmp_closest_marker.set_offset( glm::vec2( -.5f, -.5f ) );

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
	clean_ogl_obj( ground );
	for ( Road& road : road_segments ) {
		clean_ogl_obj( road.road_export.road_gpu );
	}
}

void App::clean() {
	clean_shaders();
	clean_textures();
	clean_geometry();
}
#pragma endregion

void App::tick() {
	tick_time += tick_dt;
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

	if ( middle_mouse_held && selected_road != -1 ) {
		load_mouse_ground_pos_into_vector();
		glm::vec2 closest_pos = glm::vec2( -3.f, -3.f );
		road_segments[ selected_road ].get_closest_parameter_to_road( mouse_ground_intersection, &closest_pos );
		tmp_closest_marker.set_base_pos( closest_pos );
	}
}

#pragma region utility
int App::generate_road_id() {
	return global_road_id++;
}

Marker* App::get_nearest_marker( const glm::vec2& nearest_to, const float& max_radius ) {
	float min_sqr_dist = max_radius * max_radius;
	Marker* min_marker = nullptr;

	for ( Road& road : road_segments ) {
		if ( !road.markers_shown ) { continue; }
		for ( Marker& marker : road.road_export.markers ) {
			glm::vec2 marker_ground_pos = marker.get_ground_pos();
			float x = marker_ground_pos.x + .5f - nearest_to.x;
			float y = marker_ground_pos.y + .5f - nearest_to.y;

			float sqr_dist = x * x + y * y; 

			if ( sqr_dist < min_sqr_dist ) {
				min_marker = &marker;
				min_sqr_dist = sqr_dist;
			}
		}
	}

	return min_marker;
}

bool App::load_mouse_ground_pos_into_vector() {
	return ray_hit_ground_plane( camera->get_ray_through_pixel( mouse_pos, window_size ), mouse_ground_intersection );
}

void App::deselect_marker() {
	selected_marker = nullptr;
}
#pragma endregion

void App::tmp_select_road( const int& new_selected_road ) {
	selected_road = new_selected_road;
	if ( selected_road == -1 ) { return; }

	for ( Marker& marker : road_segments[ selected_road ].road_export.markers ) {
		marker.set_offset( glm::vec2( -.5f, -.5f ) );
	}
}

#pragma region rendering
void App::set_common_uniforms() {
	glm::mat4 view_proj_mtx = camera->get_view_proj_mtx();
	glUniformMatrix4fv( uniform_location( "view_proj" ), 1, GL_FALSE, glm::value_ptr( view_proj_mtx ) );
}

void App::draw_ogl_obj( const OGL_obj& ogl_obj, const glm::mat4& world_mtx ) {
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

	draw_ogl_obj( ground, glm::scale( glm::translate( glm::mat4( 1.f ), glm::vec3( -.5f, 0.f, -.5f ) * ground_size ), glm::vec3( 1.f, 1.f, 1.f) * ground_size ) );
}

void App::render_all_markers() {
	glUseProgram( non_lit_ground_sdr_with_local_texturing );
	glBindSampler( 0, pixel_2d_sampler_id );

	set_common_uniforms();

	glBindTextureUnit( 0, marker_texture_id );
	glUniform1i( uniform_location( "used_texture" ), 0 );

	float scale = camera_dist * marker_relative_scale * camera_fov_y_degrees / 90.f;

	for ( Road& road : road_segments ) {
		if ( !road.markers_shown ) { continue; }
		for ( Marker& marker : road.road_export.markers ) {
			if ( &marker == selected_marker ) { continue; }

			glm::vec2 marker_ground_pos = marker.get_base_pos() + marker.get_offset() * scale;
			glm::mat4 current_marker_world_mtx(
				glm::vec4( scale, 0.f, 0.f, 0.f ),
				glm::vec4( 0.f, scale, 0.f, 0.f ),
				glm::vec4( 0.f, 0.f, scale, 0.f ),
				glm::vec4( marker_ground_pos.x, 0.f, marker_ground_pos.y, 1.f )
			);

			draw_ogl_obj( marker_gpu, current_marker_world_mtx );
		}
	}

	if ( middle_mouse_held ) {
		const float held_scale = scale / 2.f;
		glm::vec2 marker_ground_pos = tmp_closest_marker.get_base_pos() + tmp_closest_marker.get_offset() * held_scale;
		glm::mat4 current_marker_world_mtx(
			glm::vec4( held_scale, 0.f, 0.f, 0.f ),
			glm::vec4( 0.f, held_scale, 0.f, 0.f ),
			glm::vec4( 0.f, 0.f, held_scale, 0.f ),
			glm::vec4( marker_ground_pos.x, 0.f, marker_ground_pos.y, 1.f )
		);

		draw_ogl_obj( marker_gpu, current_marker_world_mtx );
	}
}

void App::render_selected_marker() {
	glUseProgram( outline_shader );
	glBindSampler( 0, pixel_2d_sampler_id );

	set_common_uniforms();

	glBindTextureUnit( 0, marker_texture_id );
	glUniform1i( uniform_location( "used_texture" ), 0 );

	float scale = camera_dist * marker_relative_scale * camera_fov_y_degrees / 90.f;

	glm::vec2 marker_ground_pos = selected_marker->get_base_pos() + selected_marker->get_offset() * scale;
	glm::mat4 current_marker_world_mtx(
		glm::vec4( scale, 0.f, 0.f, 0.f ),
		glm::vec4( 0.f, scale, 0.f, 0.f ),
		glm::vec4( 0.f, 0.f, scale, 0.f ),
		glm::vec4( marker_ground_pos.x, 0.f, marker_ground_pos.y, 1.f )
	);

	draw_ogl_obj( marker_gpu, current_marker_world_mtx );
}

void App::render_all_roads() {
	glUseProgram( test_shader );
	glBindSampler( 0, pixel_2d_sampler_id );

	set_common_uniforms();

	glBindTextureUnit( 0, test_texture_id );
	glUniform1i( uniform_location( "test_texture" ), 0 );

	for ( Road& road : road_segments ) {
		draw_ogl_obj( road.road_export.road_gpu, glm::mat4( 1.0f ) );
	}
}

void App::render() {
	glClear( GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT );
	draw_call_count = 0;
	triangles_rendered = 0;
	line_segments_rendered = 0;

	#pragma region render 2d ground
	glDisable( GL_DEPTH_TEST );

	render_ground();

	render_all_roads();

	render_all_markers();
	if ( selected_marker ) {
		render_selected_marker();
	}

	glEnable( GL_DEPTH_TEST );
	#pragma endregion

	glBindTextureUnit( 0, 0 );
	glBindSampler( 0, 0 );
	glBindVertexArray( 0 );
	glUseProgram( 0 );
}
#pragma endregion

#pragma region ImGui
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
		selected_marker = nullptr;
		tmp_select_road( selected_road );
	}
	if ( selected_road != -1 && ImGui::CollapsingHeader( "Road" ) ) {
		Road& road = road_segments[ selected_road ];
		ImGui::Checkbox( "Markers Shown", &road.markers_shown );

		ImGui::SameLine();
		if ( ImGui::Button( "Regenerate" ) ) {
			road_segments[ selected_road ].regenerate_road();
		}

		if ( ImGui::SliderInt( "Road Offset Setting", &road.offset_setting, 0, road.get_offset_setting_option_count() ) ) {
			road.offset_setting_changed();
			road.regenerate_road( tmp_road_lowres );
		}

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

		if ( ImGui::Button( "Add" ) ) {
			lanes.emplace_back();
			dirty = true;
		}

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

			ImGui::EndPopup();
		} else {
			lane_edited = -1;
		}

		if ( dirty ) {
			road_segments[ selected_road ].regenerate_road( tmp_road_lowres );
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
	if ( event.button == SDL_BUTTON_MIDDLE ) {
		middle_mouse_held = true;	
	}

	switch ( key_modifier ) {
	case Modifier::none:
		if ( event.button == SDL_BUTTON_LEFT ) {
			if ( load_mouse_ground_pos_into_vector() ) {
				selected_marker = get_nearest_marker( mouse_ground_intersection, marker_grab_radius );
				if ( selected_marker ) {
					mouse_drag_offset = mouse_ground_intersection - selected_marker->get_ground_pos() + selected_marker->get_offset();
					mouse_dragging = true;
				}
			}
		}
		break;
	case Modifier::ctrl:
		if ( selected_road != -1 ) {
			unsigned int segment_id = -1;
			unsigned int point_id = -1;
			if ( event.button == SDL_BUTTON_LEFT && load_mouse_ground_pos_into_vector() ) {
				selected_marker = get_nearest_marker( mouse_ground_intersection, marker_grab_radius );
				if ( selected_marker ) {
					read_marker_id( selected_marker->get_id(), segment_id, point_id );
					selected_marker->get_road_connection()->extend_segment( point_id == 0 );
				}
			} else if ( event.button == SDL_BUTTON_RIGHT && load_mouse_ground_pos_into_vector() ) {
				selected_marker = get_nearest_marker( mouse_ground_intersection, marker_grab_radius );
				if ( selected_marker ) {
					read_marker_id( selected_marker->get_id(), segment_id, point_id );
					selected_marker->get_road_connection()->remove_segment( point_id == 0 );
				}
			}
			tmp_select_road( selected_road );
			
			break;
		}
		break;
	case Modifier::ctrl_alt_shift:
		if ( event.button == SDL_BUTTON_RIGHT ) {
			selected_marker = nullptr;
			selected_road = -1;
		}
		break;
	}
}

void App::mouse_up( const SDL_MouseButtonEvent& event ) {
	if ( event.button == SDL_BUTTON_MIDDLE ) {
		middle_mouse_held = false;
	}

	if ( selected_road != -1 && selected_marker && road_segments[ selected_road ].get_id() == selected_marker->get_road_connection()->get_id() ) {
		road_segments[ selected_road ].regenerate_road();
	}
	mouse_dragging = false;
	selected_marker = nullptr;
}

void App::mouse_scroll( const SDL_MouseWheelEvent& event ) {
	camera->mouse_scroll( event );
}

void App::mouse_move( const SDL_MouseMotionEvent& event ) {
	mouse_pos.x = event.x;
	mouse_pos.y = event.y;

	camera->mouse_move( event );

	if ( mouse_dragging ) {
		if ( selected_marker ) {
			if ( load_mouse_ground_pos_into_vector() ) {
				selected_marker->set_base_pos( mouse_ground_intersection - mouse_drag_offset );
			} else {
				mouse_dragging = false;
				selected_marker = nullptr;
			}
		} else {
			mouse_dragging = false;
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