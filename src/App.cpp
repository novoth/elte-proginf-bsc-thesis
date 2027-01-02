#include "app.h"

#include <imgui.h>

app::app() {
	saved_camera = new camera( this );

	//glPolygonMode(GL_FRONT_AND_BACK,GL_LINE);

	tmp_closest_marker = marker( nullptr, nullptr );
}

app::~app() {
	delete saved_camera;
}

#pragma region initialization
void app::init_debug_callback() {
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

void app::init_shaders() {
	ground_shader = glCreateProgram();
	attach_shader( ground_shader, GL_VERTEX_SHADER, "shader/2d_road/road.vert" );
	attach_shader( ground_shader, GL_FRAGMENT_SHADER, "shader/2d_road/road.frag" );
	link_program( ground_shader );

	marker_shader = glCreateProgram();
	attach_shader( marker_shader, GL_VERTEX_SHADER, "shader/2d_road/marker.vert" );
	attach_shader( marker_shader, GL_FRAGMENT_SHADER, "shader/2d_road/marker.frag" );
	link_program( marker_shader );
}

void app::init_textures() {
	glCreateSamplers( 1, &pixel_2d_sampler_id );
	glSamplerParameteri( pixel_2d_sampler_id, GL_TEXTURE_WRAP_S, GL_REPEAT );
	glSamplerParameteri( pixel_2d_sampler_id, GL_TEXTURE_WRAP_T, GL_REPEAT );
	glSamplerParameteri( pixel_2d_sampler_id, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
	glSamplerParameteri( pixel_2d_sampler_id, GL_TEXTURE_MAG_FILTER, GL_NEAREST );

	img test_img = load_img_from_file( "asset/atlas.png" );
	glCreateTextures( GL_TEXTURE_2D, 1, &test_texture_id );
	glTextureStorage2D( test_texture_id, mip_level_count( test_img ), GL_RGBA8, test_img.width, test_img.height );
	glTextureSubImage2D( test_texture_id, 0, 0, 0, test_img.width, test_img.height, GL_RGBA, GL_UNSIGNED_BYTE, test_img.data() );
	glGenerateTextureMipmap( test_texture_id );

	img marker_img = load_img_from_file( "asset/marker.png" );
	glCreateTextures( GL_TEXTURE_2D, 1, &marker_texture_id );
	glTextureStorage2D( marker_texture_id, mip_level_count( marker_img ), GL_RGBA8, marker_img.width, marker_img.height );
	glTextureSubImage2D( marker_texture_id, 0, 0, 0, marker_img.width, marker_img.height, GL_RGBA, GL_UNSIGNED_BYTE, marker_img.data() );
	glGenerateTextureMipmap( marker_texture_id );
}

void app::init_geometry() {
	const float hgs = ground_size / 2.f;

	mesh ground_gpu = {
		std::vector<vertex>{
			{ glm::vec3( -hgs, 0.f, -hgs ), glm::vec3( 0.f, 1.f, 0.f ), glm::vec2( -hgs, -hgs ), 0.f },
			{ glm::vec3( -hgs, 0.f,  hgs ), glm::vec3( 0.f, 1.f, 0.f ), glm::vec2( -hgs,  hgs ), 0.f },
			{ glm::vec3(  hgs, 0.f, -hgs ), glm::vec3( 0.f, 1.f, 0.f ), glm::vec2(  hgs, -hgs ), 0.f },
			{ glm::vec3(  hgs, 0.f,  hgs ), glm::vec3( 0.f, 1.f, 0.f ), glm::vec2(  hgs,  hgs ), 0.f },
		},
		std::vector<GLuint>{
			0, 1, 2,
			2, 1, 3,
		}
	};
	ground = create_obj_from_mesh( ground_gpu );

	mesh marker_mesh = {
		std::vector<vertex>{
			{ glm::vec3( 0.f, 0.f, 0.f ), glm::vec3( 0.f, 1.f, 0.f ), glm::vec2( 0.f, 0.f ), 100.f },
			{ glm::vec3( 0.f, 0.f, 1.f ), glm::vec3( 0.f, 1.f, 0.f ), glm::vec2( 0.f, 1.f ), 100.f },
			{ glm::vec3( 1.f, 0.f, 0.f ), glm::vec3( 0.f, 1.f, 0.f ), glm::vec2( 1.f, 0.f ), 100.f },
			{ glm::vec3( 1.f, 0.f, 1.f ), glm::vec3( 0.f, 1.f, 0.f ), glm::vec2( 1.f, 1.f ), 100.f },
	},
		std::vector<GLuint>{
			0, 1, 2,
			2, 1, 3,
	}
	};
	marker_gpu = create_obj_from_mesh( marker_mesh );
}

bool app::init() {
	init_debug_callback();

	saved_camera->set_view( glm::vec3( 0.f, 5.f, 2.f ), glm::vec3( 0.f, 1.f, 0.f ), glm::vec3( 0.f, 0.f, 0.f ) );

	glClearColor( 0.627f, 0.835f, 0.922f, 1.0f );

	glEnable( GL_CULL_FACE );
	glCullFace( GL_BACK );
	glEnable( GL_DEPTH_TEST );

	init_shaders();
	init_textures();
	init_geometry();

	// tmp road generation
	road_segments.push_back( std::make_unique< road >( generate_road_id() ) );
	road& placed_road = *road_segments.back();
	placed_road.deselect_marker_callback = [ this ]() { deselect_marker(); };
	placed_road.set_start_position( mouse_ground_intersection );
	placed_road.extend_segment();
	placed_road.regenerate_local_merged_lanes();
	placed_road.regenerate_markers();
	placed_road.offset_setting_changed();
	placed_road.regenerate_road();

	tmp_closest_marker.set_offset( glm::vec2( -.5f, -.5f ) );
	tmp_closest_marker.multiply_color = glm::vec3( 1.f, 1.f, 1.f );

	return true;
}
#pragma endregion

#pragma region cleanup
void app::clean_shaders() {
	glDeleteProgram( ground_shader );
	glDeleteProgram( marker_shader );
}

void app::clean_textures() {
	glDeleteSamplers( 1, &pixel_2d_sampler_id );

	glDeleteTextures( 1, &test_texture_id );
}

void app::clean_geometry() {
	clean_ogl_obj( ground );
	for ( const std::unique_ptr< road >& ptr : road_segments ) {
		road& current_road = *ptr;
		clean_ogl_obj( current_road.road_export.road_gpu );
	}
}

void app::clean() {
	clean_shaders();
	clean_textures();
	clean_geometry();
}
#pragma endregion

void app::tick() {
	tick_time += tick_dt;
}

void app::update( const float dt ) {
	tick_accum += dt * tick_rate;
	app_time += dt;
	if ( rotating_markers ) {
		marker_rotate_time += dt;
	}
	while ( tick_accum >= tick_dt ) {
		tick();
		tick_accum -= tick_dt;
	}

	saved_camera->update( dt );
	camera_dist = saved_camera->get_dist();
	camera_fov_y_degrees = glm::degrees( saved_camera->get_fov_y() );
	marker_grab_radius = camera_dist * marker_relative_scale * camera_fov_y_degrees / 180.f;

	if ( middle_mouse_held && selected_road ) {
		load_mouse_ground_pos_into_vector();
		glm::vec2 closest_pos = glm::vec2( -3.f, -3.f );
		selected_road->get_closest_parameter_to_road( mouse_ground_intersection, &closest_pos );
		tmp_closest_marker.set_base_pos( closest_pos );
	}
}

#pragma region utility
int app::generate_road_id() {
	return global_road_id++;
}

marker* app::get_nearest_marker( const glm::vec2& nearest_to, const float& max_radius ) {
	float min_sqr_dist = max_radius * max_radius;
	marker* min_marker = nullptr;

	for ( const std::unique_ptr< road >& ptr : road_segments ) {
		road& current_road = *ptr;
		if ( ( selected_road && current_road.get_id() != selected_road->get_id() ) && !current_road.get_force_marker_status() ) {
			continue;
		}

		for ( marker& current_marker : current_road.road_export.markers ) {
			glm::vec2 marker_ground_pos = current_marker.get_ground_pos();
			float x = marker_ground_pos.x + .5f - nearest_to.x;
			float y = marker_ground_pos.y + .5f - nearest_to.y;

			float sqr_dist = x * x + y * y; 

			if ( sqr_dist < min_sqr_dist ) {
				min_marker = &current_marker;
				min_sqr_dist = sqr_dist;
			}
		}
	}

	return min_marker;
}

bool app::load_mouse_ground_pos_into_vector() {
	return ray_hit_ground_plane( saved_camera->get_ray_through_pixel( mouse_pos, window_size ), mouse_ground_intersection );
}

void app::deselect_marker() {
	selected_marker = nullptr;
}

void app::check_all_road_intersections() {
	std::vector< std::vector< glm::vec2 > > all_outlines = {};

	for ( const std::unique_ptr< road >& ptr : road_segments ) {
		road& current_road = *ptr;
		all_outlines.emplace_back( current_road.road_export.outline_circular_linestrip );
	}

	std::vector< glm::vec2 > intersections = get_multi_linestrips_intersections( all_outlines );

	roads_intersections_markers.clear();
	for ( const glm::vec2& current_intersection : intersections ) {
		marker current_marker = marker();
		current_marker.set_base_pos( current_intersection );
		current_marker.set_offset( glm::vec2( -.5f, -.5f ) );
		current_marker.multiply_color = glm::vec3( .8f, .2f, .2f );
		current_marker.set_id( fill_marker_id( 0, 0 ) );
		current_marker.lock();

		roads_intersections_markers.emplace_back( current_marker );
	}
}
#pragma endregion

void app::tmp_select_road( const int& new_selected_road ) {
	if ( new_selected_road < 0 ) {
		selected_road = nullptr;
		return;
	}

	selected_road = road_segments[ new_selected_road ].get();
	if ( selected_road ) { return; }

	selected_road->regenerate_markers();
}

#pragma region rendering
void app::set_common_uniforms() {
	glm::mat4 view_proj_mtx = saved_camera->get_view_proj_mtx();
	glUniformMatrix4fv( uniform_location( "view_proj" ), 1, GL_FALSE, glm::value_ptr( view_proj_mtx ) );
}

void app::draw_ogl_obj( const ogl_obj& in_ogl_obj, const glm::mat4& world_mtx ) {
	++draw_call_count;
	glUniformMatrix4fv( uniform_location( "world" ), 1, GL_FALSE, glm::value_ptr( world_mtx ) );
	glUniformMatrix4fv( uniform_location( "world_i_t" ), 1, GL_FALSE, glm::value_ptr( glm::transpose( glm::inverse( world_mtx ) ) ) );
	glBindVertexArray( in_ogl_obj.vao_id );
	if ( in_ogl_obj.is_lines ) {
		line_segments_rendered += in_ogl_obj.count;
		glDrawElements( GL_LINE_STRIP, in_ogl_obj.count, GL_UNSIGNED_INT, nullptr );
	} else {
		triangles_rendered += in_ogl_obj.count / 3;
		glDrawElements( GL_TRIANGLES, in_ogl_obj.count, GL_UNSIGNED_INT, nullptr );
	}
}

void app::render_ground() {
	glUseProgram( ground_shader );
	glBindSampler( 0, pixel_2d_sampler_id );

	set_common_uniforms();

	glBindTextureUnit( 0, test_texture_id );
	glUniform1i( uniform_location( "test_texture" ), 0 );
	glUniform1f( uniform_location( "tex_scale" ), 4.f * std::floor( camera_dist / 30.f ) + 4.f );

	draw_ogl_obj( ground, glm::mat4( 1.f ) );
}

void app::render_all_markers() {
	glUseProgram( marker_shader );
	glBindSampler( 0, pixel_2d_sampler_id );

	set_common_uniforms();

	glBindTextureUnit( 0, marker_texture_id );
	glUniform1i( uniform_location( "used_texture" ), 0 );
	glUniform1f( uniform_location( "highlight_amount" ), 0.2f );

	float scale = camera_dist * marker_relative_scale * camera_fov_y_degrees / 90.f;

	const glm::mat4 preprocess_mtx = glm::translate( glm::mat4( 1.f ), vec2_to_vec3_y0( -tmp_closest_marker.get_offset() ) ) * glm::rotate( glm::mat4( 1.f ), marker_rotate_time, glm::vec3( 0.f, 1.f, 0.f ) ) * glm::translate( glm::mat4( 1.f ), vec2_to_vec3_y0( tmp_closest_marker.get_offset() ) );

	for ( const std::unique_ptr< road >& ptr : road_segments ) {
		if ( ( !selected_road || ptr->get_id() != selected_road->get_id() ) && !ptr->get_force_marker_status() ) {
			continue;
		}
		
		for ( marker& current_marker : ptr->road_export.markers ) {
			if ( &current_marker == selected_marker ) { continue; }

			glUniform3fv( uniform_location( "mult_color" ), 1, glm::value_ptr( current_marker.multiply_color ) );

			glm::vec2 marker_ground_pos = current_marker.get_base_pos() + current_marker.get_offset() * scale;
			glm::mat4 current_marker_world_mtx(
				glm::vec4( scale, 0.f, 0.f, 0.f ),
				glm::vec4( 0.f, scale, 0.f, 0.f ),
				glm::vec4( 0.f, 0.f, scale, 0.f ),
				glm::vec4( marker_ground_pos.x, 0.f, marker_ground_pos.y, 1.f )
			);

			draw_ogl_obj( marker_gpu, current_marker_world_mtx * preprocess_mtx );
		}
	}
	
	const float held_scale = scale / 2.f;

	for ( marker& current_marker : roads_intersections_markers ) {
		if ( &current_marker == selected_marker ) { continue; }

		glUniform3fv( uniform_location( "mult_color" ), 1, glm::value_ptr( current_marker.multiply_color ) );

		glm::vec2 marker_ground_pos = current_marker.get_base_pos() + current_marker.get_offset() * held_scale;
		glm::mat4 current_marker_world_mtx(
			glm::vec4( held_scale, 0.f, 0.f, 0.f ),
			glm::vec4( 0.f, held_scale, 0.f, 0.f ),
			glm::vec4( 0.f, 0.f, held_scale, 0.f ),
			glm::vec4( marker_ground_pos.x, 0.f, marker_ground_pos.y, 1.f )
		);

		draw_ogl_obj( marker_gpu, current_marker_world_mtx * preprocess_mtx );
	}

	if ( middle_mouse_held ) {
		glm::vec2 marker_ground_pos = tmp_closest_marker.get_base_pos() + tmp_closest_marker.get_offset() * held_scale;
		glm::mat4 current_marker_world_mtx(
			glm::vec4( held_scale, 0.f, 0.f, 0.f ),
			glm::vec4( 0.f, held_scale, 0.f, 0.f ),
			glm::vec4( 0.f, 0.f, held_scale, 0.f ),
			glm::vec4( marker_ground_pos.x, 0.f, marker_ground_pos.y, 1.f )
		);

		glUniform3fv( uniform_location( "mult_color" ), 1, glm::value_ptr( tmp_closest_marker.multiply_color ) );

		draw_ogl_obj( marker_gpu, current_marker_world_mtx * preprocess_mtx );
	}
}

void app::render_selected_marker() {
	glUseProgram( marker_shader );
	glBindSampler( 0, pixel_2d_sampler_id );

	set_common_uniforms();

	glBindTextureUnit( 0, marker_texture_id );
	glUniform1i( uniform_location( "used_texture" ), 0 );
	glUniform1f( uniform_location( "highlight_amount" ), 0.2f );
	glUniform3fv( uniform_location( "mult_color" ), 1, glm::value_ptr( selected_marker->multiply_color ) );

	float scale = camera_dist * marker_relative_scale * camera_fov_y_degrees / 90.f;

	const glm::mat4 preprocess_mtx = glm::translate( glm::mat4( 1.f ), vec2_to_vec3_y0( -selected_marker->get_offset() ) ) * glm::rotate( glm::mat4( 1.f ), marker_rotate_time, glm::vec3( 0.f, 1.f, 0.f ) ) * glm::translate( glm::mat4( 1.f ), vec2_to_vec3_y0( selected_marker->get_offset() ) );
	const float local_scale = scale * 1.2f;

	glm::vec2 marker_ground_pos = selected_marker->get_base_pos() + selected_marker->get_offset() * local_scale;
	glm::mat4 current_marker_world_mtx(
		glm::vec4( local_scale, 0.f, 0.f, 0.f ),
		glm::vec4( 0.f, local_scale, 0.f, 0.f ),
		glm::vec4( 0.f, 0.f, local_scale, 0.f ),
		glm::vec4( marker_ground_pos.x, 0.f, marker_ground_pos.y, 1.f )
	);

	draw_ogl_obj( marker_gpu, current_marker_world_mtx * preprocess_mtx );
}

void app::render_all_roads() {
	glUseProgram( ground_shader );
	glBindSampler( 0, pixel_2d_sampler_id );

	set_common_uniforms();

	glBindTextureUnit( 0, test_texture_id );
	glUniform1i( uniform_location( "test_texture" ), 0 );
	glUniform1f( uniform_location( "tex_scale" ), 2.5f );

	if ( selected_road && selected_road->road_export.valid ) {
			GLfloat line_width;
			glGetFloatv( GL_LINE_WIDTH, &line_width );
			glLineWidth( 10.f );

			draw_ogl_obj( selected_road->road_export.outline_gpu, glm::mat4( 1.0f ) );

			glLineWidth( line_width );
	}

	for ( const std::unique_ptr< road >& ptr : road_segments ) {
		draw_ogl_obj( ptr->road_export.road_gpu, glm::mat4( 1.0f ) );
	}
}

void app::render() {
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
void app::render_gui() {
	if ( show_imgui ) {
		//ImGui::ShowDemoWindow();
		//ImGui::ShowStyleEditor();

		ImGui::SetNextWindowPos( ImVec2( 4, 4 ) );
		ImGui::SetNextWindowSizeConstraints( ImVec2( window_size.x - 8, 0 ), ImVec2( window_size.x - 8, window_size.y - 8 ) );
		ImGui::Begin( "Top Bar", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar );

		ImGui::Checkbox( "Info", &show_info_window );
		ImGui::SameLine();

		ImGui::Checkbox( "Settings", &show_settings_window );

		ImGui::End();

		if ( show_settings_window ) {
			render_settings_window();
		}

		if ( show_info_window ) {
			render_info_window();
		}
	
		for ( const std::unique_ptr< road >& ptr : road_segments ) {
			if ( !ptr->get_lock_window_status() && ( !selected_road || ptr->get_id() != selected_road->get_id() ) ) {
				continue;
			}

			render_road_window( *ptr );
		}
	}
}

void app::render_settings_window() {
	ImGui::Begin( "Settings", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse );

	float camera_fov_deg = glm::degrees( saved_camera->get_fov_y() );
	if ( ImGui::SliderFloat( "FOV", &camera_fov_deg, 10.f, 150.f, "%.0f" ) ) {
		saved_camera->set_fov_y( glm::radians( camera_fov_deg ) );
	}
	
	ImGui::Checkbox( "Rotating markers", &rotating_markers );
	ImGui::SameLine();
	if ( ImGui::Button( "Reset Rotation" ) ) {
		marker_rotate_time = 0.f;
	}

	ImGui::End();
}

void app::render_info_window() {
	ImGui::Begin( "Info ", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse );

	ImGui::Text( "FPS: %.1f", ImGui::GetIO().Framerate );
	ImGui::Text( "Draw Calls: %d", draw_call_count);
	ImGui::Text( "Triangles: %d", triangles_rendered );
	ImGui::Text( "Lines: %d", line_segments_rendered );

	ImGui::Text( "Facing: %c", orientation_char_from_camera_u( saved_camera->u ) );

	ImGui::End();
}

void app::render_road_lane_editor_gui( road& about ) {
	ImGui::SeparatorText( "Lanes" );

	std::vector< lane >& lanes = about.lanes;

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
			label = "lane #?";
		} else {
			label = lanes[ i ].name.c_str();
		}

		ImGui::Selectable( label, about.lane_edited == i, ImGuiSelectableFlags_AllowDoubleClick, ImVec2( 180, 0 ) );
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
		about.lane_edited = edit_index;
		ImGui::OpenPopup( "Edit lane" );
	}

	bool is_modal_open = true;

	if ( is_modal_open && ImGui::BeginPopupModal( "Edit lane", nullptr, ImGuiWindowFlags_AlwaysAutoResize ) ) {
		int lane_edited = 0;
		if ( about.lane_edited >= 0 && about.lane_edited < static_cast< int >( lanes.size() ) ) {
			lane& edited_lane = lanes[ about.lane_edited ];

			char lane_name[ 16 ];
			std::snprintf( lane_name, sizeof( lane_name ), "%s", edited_lane.name.c_str() );

			if ( ImGui::InputText( "Name", lane_name, sizeof( lane_name ) ) ) {
				dirty = true;
				edited_lane.name = lane_name;
			}

			int type = static_cast< int >( edited_lane.type );
			if ( ImGui::Combo( "Type", &type, lane_type_strings, 4 ) ) {
				edited_lane.type = static_cast< lane_type >( type );
				dirty = true;
			}

			if ( ImGui::SliderFloat( "Width", &edited_lane.width, 1.f, 5.f, "%.2f", ImGuiSliderFlags_AlwaysClamp ) ) {
				edited_lane.width = std::round( 20.f * edited_lane.width ) / 20.f;
				dirty = true;
			}

			ImGui::BeginDisabled( true );
			if ( ImGui::Checkbox( "Raised", &edited_lane.raised ) ) {
				dirty = true;
			}
			ImGui::EndDisabled();

			ImGui::SameLine();
			if ( ImGui::Button( "Close" ) ) {
				is_modal_open = false;
			}
		} else {
			ImGui::CloseCurrentPopup();	
		}

		ImGui::EndPopup();
	}

	if ( !is_modal_open ) {
		about.lane_edited = -1;
	}

	if ( dirty ) {
		about.regenerate_road( tmp_road_lowres );
	}
}

void app::render_road_window( road& about ) {
	std::stringstream ss;
	ss << "Road #" << about.get_id();

	ImGui::Begin( ss.str().c_str(), nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse );

	bool lws = about.get_lock_window_status();
	ImGui::Checkbox( "Lock Open", &lws );
	about.set_lock_window_status( lws );

	ImGui::SameLine();
	bool fms = about.get_force_marker_status();
	ImGui::Checkbox( "Fore Markers Shown", &fms );
	about.set_force_marker_status( fms );
	
	if ( ImGui::Button( "Regenerate Geometry" ) ) {
		about.regenerate_road();
	}

	ImGui::Text( "Length: r: %.2f, c: %.2f, l: %.2f", about.right_len, about.center_len, about.left_len );
	ImGui::Text( "Width: r: %.2f, l: %.2f, sum: %.2f", about.right_width, about.left_width, about.left_width + about.right_width );

	if ( ImGui::SliderInt( "Road Offset Setting", &about.offset_setting, 0, about.get_offset_setting_option_count() ) ) {
		about.offset_setting_changed();
		about.regenerate_road( tmp_road_lowres );
	}

	app::render_road_lane_editor_gui( about );

	ImGui::End();
}
#pragma endregion

#pragma region event handling
void app::keyboard_down( const SDL_KeyboardEvent& event ) {
	saved_camera->keyboard_down( event );
	if ( event.key == SDLK_LCTRL ) {
		key_mod_set( key_modifier, modifier::ctrl );
	} else if ( event.key == SDLK_LALT ) {
		key_mod_set( key_modifier, modifier::alt );
	} else if ( event.key == SDLK_LSHIFT ) {
		key_mod_set( key_modifier, modifier::shift );
	} else if ( event.key == SDLK_F1 ) {
		show_imgui = !show_imgui;
	} else if ( event.key == SDLK_SPACE ) {
		if ( selected_road && load_mouse_ground_pos_into_vector() ) {
			selected_road->split_at_param( selected_road->get_closest_parameter_to_road( mouse_ground_intersection, nullptr ) );
		}
	} else if ( event.key == SDLK_M ) {
		if ( selected_road && load_mouse_ground_pos_into_vector() ) {
			selected_marker = get_nearest_marker( mouse_ground_intersection, marker_grab_radius );
			if ( selected_marker ) {
				selected_road->merge_at_marker( *selected_marker );
			}
		}
	} else if ( event.key == SDLK_N && load_mouse_ground_pos_into_vector() ) {

		road_segments.push_back( std::make_unique< road >( generate_road_id() ) );
		road& placed_road = *road_segments.back();
		placed_road.deselect_marker_callback = [ this ]() { deselect_marker(); };
		placed_road.set_start_position( mouse_ground_intersection );
		placed_road.extend_segment();
		placed_road.regenerate_local_merged_lanes();
		placed_road.regenerate_markers();
		placed_road.offset_setting_changed();
		placed_road.regenerate_road();
	} else if ( event.key == SDLK_C ) {
		check_all_road_intersections();
	} else if ( event.key == SDLK_BACKSPACE ) {
		if ( selected_road ) {
			deselect_marker();
			int i = 0;
			for ( ; i < static_cast< int >( road_segments.size() ); ++i ) {
				if ( road_segments[ i ]->get_id() == selected_road->get_id() ) {
					break;
				}
			}
			road_segments.erase( road_segments.begin() + i );
			selected_road = nullptr;
		}
	}
}

void app::keyboard_up( const SDL_KeyboardEvent& event ) {
	saved_camera->keyboard_up( event );
	if ( event.key == SDLK_LCTRL ) {
		key_mod_remove( key_modifier, modifier::ctrl );
	} else if ( event.key == SDLK_LALT ) {
		key_mod_remove( key_modifier, modifier::alt );
	} else if ( event.key == SDLK_LSHIFT ) {
		key_mod_remove( key_modifier, modifier::shift );
	}
}

void app::mouse_down( const SDL_MouseButtonEvent& event ) {
	if ( event.button == SDL_BUTTON_MIDDLE ) {
		middle_mouse_held = true;	
	}

	switch ( key_modifier ) {
	case modifier::none:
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
	case modifier::ctrl:
		if ( selected_road ) {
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
			selected_road->regenerate_markers();
			
			break;
		}
		break;
	case modifier::ctrl_alt_shift:
		if ( event.button == SDL_BUTTON_RIGHT ) {
			selected_marker = nullptr;
			tmp_select_road( -1 );
		}
		break;
	case modifier::shift:
		if ( event.button == SDL_BUTTON_LEFT && load_mouse_ground_pos_into_vector() ) {
			tmp_select_road( -1 );
			int i = 0;
			for ( const std::unique_ptr< road >& ptr : road_segments ) {
				road& current_road = *ptr;
				if ( current_road.is_point_in_road( mouse_ground_intersection ) ) {
					deselect_marker();
					tmp_select_road( i );
					break;
				}
				++i;
			}
		}
		break;
	}
}

void app::mouse_up( const SDL_MouseButtonEvent& event ) {
	if ( event.button == SDL_BUTTON_MIDDLE ) {
		middle_mouse_held = false;
	}

	if ( selected_road && selected_marker && selected_road->get_id() == selected_marker->get_road_connection()->get_id() ) {
		selected_road->regenerate_road();
	}
	mouse_dragging = false;
	selected_marker = nullptr;
}

void app::mouse_scroll( const SDL_MouseWheelEvent& event ) {
	saved_camera->mouse_scroll( event );
}

void app::mouse_move( const SDL_MouseMotionEvent& event ) {
	mouse_pos.x = event.x;
	mouse_pos.y = event.y;

	saved_camera->mouse_move( event );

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

void app::resize( int width, int height ) {
	window_size = glm::vec2( width, height );

	glViewport( 0, 0, width, height );
	saved_camera->set_aspect( (float)width / height );
}

void app::other_event( const SDL_Event& event ) {
	
}
#pragma endregion