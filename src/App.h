#pragma once

#include <GL/glew.h>

#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "util/U_ogl.h"
#include "util/SDL_GLDebugMessageCallback.h"

#include "util/Camera.h"
#include "Road.h"

class App
{
public:
	App();
	~App();

	void update( const float dt );

	bool init();
	void clean();

	inline glm::vec2 get_mouse_pos() { return mouse_pos; }
	inline glm::vec2 get_window_size() { return window_size; }
	inline Modifier get_key_modifier() { return key_modifier; }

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

private:

	int generate_road_id();
	int global_road_id = 0;

	void init_debug_callback();

	void init_shaders();
	void clean_shaders();

	void init_textures();
	void clean_textures();

	void init_geometry();
	void clean_geometry();

	int get_nearest_marker_id( const glm::vec2 nearest_to, const float max_radius );
	bool load_mouse_ground_pos_into_vector();

	void set_common_uniforms();
	void draw_ogl_obj( OGL_obj ogl_obj, const glm::mat4& world_mtx );
	void render_ground();
	void render_all_markers();
	void render_selected_marker();

	bool show_imgui = true;
	void render_selected_road_lane_editor_gui();
	bool show_info_window = true;
	void render_info_window();
	bool show_settings_window = true;
	void render_settings_window();

	int triangles_rendered = 0;
	int line_segments_rendered = 0;
	int draw_call_count = 0;


	void tick();
	float tick_rate = 1.f;
	float tick_dt = .1f;
	float tick_accum = 0.f;
	float tick_time = 0.f;

	OGL_obj marker = {};
	OGL_obj ground = {};

	GLuint test_shader = 0;
	GLuint ground_shader = 0;
	GLuint non_lit_ground_sdr_with_local_texturing = 0;
	GLuint outline_shader = 0;

	GLuint debug_shader = 0;

	GLuint pixel_2d_sampler_id = 0;

	GLuint test_texture_id = 0;
	GLuint marker_texture_id = 0;

	float app_time = 0.f;
	const float ground_size = 1000.f;
	Modifier key_modifier = Modifier::none;

	Camera* camera;
	std::vector<Marker> markers = {};
	std::vector<Marker> move_affected_markers = {};
	float marker_relative_scale = 0.15f;
	float marker_grab_radius = 1.f;
	float camera_dist = 1.f;
	float camera_fov_y_degrees = 90.f;
	int selected_marker = -1;

	std::vector<Road> road_segments = {};
	int selected_road = -1;

	glm::vec2 mouse_ground_intersection = glm::vec2( 0.f );
	glm::vec2 mouse_drag_offset = glm::vec2( 0.f );
	bool mouse_dragging = false;

	glm::vec2 window_size = glm::vec2( 0.f );
	glm::vec2 mouse_pos = glm::vec2( 0.f );

	const float tmp_road_resolution = 0.01f;
	const float tmp_road_lowres = 0.2f;
	OGL_obj tmp_bezier_line = {};
	void tmp_render_bezier();
	void tmp_marker_moved( const Marker_moved_arg& arg );
	void tmp_select_road( const int& new_selected_road );
	OGL_obj tmp_generate_road_at_res( const float& res );

	int lane_edited = -1;
	bool showing_lane_add_modal = false;
};