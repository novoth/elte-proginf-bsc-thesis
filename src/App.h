#pragma once

#include <GL/glew.h>

#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "util/u_ogl.h"
#include "util/SDL_GLDebugMessageCallback.h"

#include "util/camera.h"
#include "road.h"

class app
{
public:
	app();
	~app();

	void update( const float dt );

	bool init();
	void clean();

	inline glm::vec2 get_mouse_pos() { return mouse_pos; }
	inline glm::vec2 get_window_size() { return window_size; }
	inline modifier get_key_modifier() { return key_modifier; }

	void render();
	void render_gui();

	void keyboard_down( const SDL_KeyboardEvent& event );
	void keyboard_up( const SDL_KeyboardEvent& event );

	void mouse_down( const SDL_MouseButtonEvent& event );
	void mouse_up( const SDL_MouseButtonEvent& event );
	void mouse_scroll( const SDL_MouseWheelEvent& event );
	void mouse_move( const SDL_MouseMotionEvent& event );

	void resize( int width, int height );

	void other_event( const SDL_Event& event );

	void deselect_marker();

private:

	void init_debug_callback();
	void init_shaders();
	void init_textures();
	void init_geometry();

	void clean_shaders();
	void clean_textures();
	void clean_geometry();

	marker* get_nearest_marker( const glm::vec2& nearest_to, const float& max_radius );
	bool load_mouse_ground_pos_into_vector();

	void set_common_uniforms();
	void draw_ogl_obj( const ogl_obj& in_ogl_obj, const glm::mat4& world_mtx );
	void render_ground();
	void render_all_markers();
	void render_selected_marker();
	void render_all_roads();

	void check_all_road_intersections();

	const float ground_size = 1000.f;
	marker tmp_closest_marker;
	
	void tmp_select_road( const int& new_selected_road );

// ===== road Manipulation =====
	std::vector< std::unique_ptr< road > > road_segments = {};
	marker* selected_marker = nullptr;
	int selected_road = -1;
	const float tmp_road_resolution = 0.01f;
	const float tmp_road_lowres = 0.2f;

	int generate_road_id();
	int global_road_id = 0;

	std::vector< marker > roads_intersections_markers = {};

// ===== Render Stats =====
	int triangles_rendered = 0;
	int line_segments_rendered = 0;
	int draw_call_count = 0;
	
// ===== Tick, Timing =====
	void tick();
	float tick_rate = 1.f;
	float tick_dt = .1f;
	float tick_accum = 0.f;
	float tick_time = 0.f;
	float app_time = 0.f;

	float marker_rotate_time = 0.f;

// ===== camera =====
	camera* saved_camera;
	float marker_relative_scale = 0.2f;
	float marker_grab_radius = 1.f;
	float camera_dist = 1.f;
	float camera_fov_y_degrees = 90.f;

// ===== Objects For GPU =====
	// - OGL Objects
	ogl_obj marker_gpu = {};
	ogl_obj ground = {};

	// - Shader IDs
	GLuint ground_shader = 0;
	GLuint marker_shader = 0;

	// - Samplers
	GLuint pixel_2d_sampler_id = 0;

	// - Texture IDs
	GLuint test_texture_id = 0;
	GLuint marker_texture_id = 0;

// ===== Keyboard, Mouse, Window
	modifier key_modifier = modifier::none;

	glm::vec2 mouse_ground_intersection = glm::vec2( 0.f );
	glm::vec2 mouse_drag_offset = glm::vec2( 0.f );
	bool mouse_dragging = false;

	glm::vec2 window_size = glm::vec2( 0.f );
	glm::vec2 mouse_pos = glm::vec2( 0.f );

	bool middle_mouse_held = false;

// ===== ImGui =====
	void render_selected_road_lane_editor_gui();
	void render_info_window();
	void render_settings_window();

	bool show_imgui = true;
	bool show_info_window = false;
	bool show_settings_window = false;

	int lane_edited = -1;
	bool showing_lane_add_modal = false;

	bool rotating_markers = true;
};