#include <GL/glew.h>

#include <iostream>

#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>

#include <imgui.h>
#include <imgui_impl_opengl3.h>
#include <imgui_impl_sdl3.h>

#include "app.h"

int main( int argc, char* args[] ) {
	
	// SDL init
	SDL_SetLogPriority( SDL_LOG_CATEGORY_ERROR, SDL_LOG_PRIORITY_ERROR );
	if ( !SDL_Init( SDL_INIT_VIDEO ) ) {
		SDL_LogError( SDL_LOG_CATEGORY_ERROR, "Error occured during SDL initialization: %s", SDL_GetError() );
		return 1;
	}
	std::atexit( SDL_Quit );

	// SDL OpenGL
	SDL_GL_SetAttribute( SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE );
	SDL_GL_SetAttribute( SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_DEBUG_FLAG ); //DEBUG mode only?

	SDL_GL_SetAttribute( SDL_GL_BUFFER_SIZE, 32 );
	SDL_GL_SetAttribute( SDL_GL_RED_SIZE,    8 );
	SDL_GL_SetAttribute( SDL_GL_GREEN_SIZE,  8 );
	SDL_GL_SetAttribute( SDL_GL_BLUE_SIZE,   8 );
	SDL_GL_SetAttribute( SDL_GL_ALPHA_SIZE,  8 );

	SDL_GL_SetAttribute( SDL_GL_DOUBLEBUFFER, 1 );

	SDL_GL_SetAttribute( SDL_GL_DEPTH_SIZE, 24 );
	
	SDL_Window* window = nullptr;
	window = SDL_CreateWindow( "Traffic Simulation - Novoth Botond", 640, 360, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE );
	if ( window == nullptr ) {
		SDL_LogError( SDL_LOG_CATEGORY_ERROR, "Error occured during SDL initialization: %s", SDL_GetError() );
		return 1;
	}

	// OpenGL context
	SDL_GLContext ogl_context = SDL_GL_CreateContext( window );
	if ( ogl_context == nullptr ) {
		SDL_LogError( SDL_LOG_CATEGORY_ERROR, "Error occured during openGL context creation: %s", SDL_GetError() );
		return 2;
	}

	SDL_GL_SetSwapInterval( 1 );

	GLenum error = glewInit();
	if ( error != GLEW_OK ) {
		SDL_LogError( SDL_LOG_CATEGORY_ERROR, "Error occured during glew initiation." );
		return 3;
	}

	int gl_version[ 2 ] = { -1, -1 };
	glGetIntegerv( GL_MAJOR_VERSION, &gl_version[ 0 ] );
	glGetIntegerv( GL_MINOR_VERSION, &gl_version[ 1 ] );

	SDL_LogInfo( SDL_LOG_CATEGORY_APPLICATION, "Running application with openGL version %d.%d", gl_version[ 0 ], gl_version[ 1 ] );

	if ( gl_version[ 0 ] == -1 || gl_version[ 1 ] == -1 ) {
		SDL_GL_DestroyContext( ogl_context );
		SDL_DestroyWindow( window );
		SDL_LogError( SDL_LOG_CATEGORY_ERROR, "Error occured during openGL context creation: could not get openGL version" );
		return 2;
	}

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGui_ImplSDL3_InitForOpenGL( window, ogl_context );
	ImGui_ImplOpenGL3_Init();

	// ImGUI styling
	{
		ImGuiStyle& s = ImGui::GetStyle();

		std::ifstream file( "style.imgui", std::ios::binary );
		if ( file )
		{
			file.read(
				reinterpret_cast<char*>(&s),
				sizeof(ImGuiStyle)
			);
			file.close();
		}

		ImVec4* colors = ImGui::GetStyle().Colors;
		colors[ImGuiCol_FrameBgHovered]         = ImVec4(0.98f, 0.75f, 0.26f, 0.40f);
		colors[ImGuiCol_FrameBgActive]          = ImVec4(0.98f, 0.75f, 0.26f, 0.67f);
		colors[ImGuiCol_TitleBg]                = ImVec4(0.98f, 0.75f, 0.26f, 1.00f);
		colors[ImGuiCol_TitleBgActive]          = ImVec4(0.98f, 0.75f, 0.26f, 1.00f);
		colors[ImGuiCol_TitleBgCollapsed]       = ImVec4(0.98f, 0.75f, 0.26f, 1.00f);
		colors[ImGuiCol_ScrollbarGrab]          = ImVec4(0.98f, 0.75f, 0.26f, 0.80f);
		colors[ImGuiCol_ScrollbarGrabHovered]   = ImVec4(0.98f, 0.75f, 0.26f, 0.85f);
		colors[ImGuiCol_ScrollbarGrabActive]    = ImVec4(0.98f, 0.75f, 0.26f, 1.00f);
		colors[ImGuiCol_CheckMark]              = ImVec4(0.98f, 0.75f, 0.26f, 1.00f);
		colors[ImGuiCol_SliderGrab]             = ImVec4(0.98f, 0.75f, 0.26f, 0.78f);
		colors[ImGuiCol_SliderGrabActive]       = ImVec4(0.98f, 0.75f, 0.26f, 0.60f);
		colors[ImGuiCol_Button]                 = ImVec4(0.98f, 0.75f, 0.26f, 0.40f);
		colors[ImGuiCol_ButtonHovered]          = ImVec4(0.98f, 0.75f, 0.26f, 1.00f);
		colors[ImGuiCol_ButtonActive]           = ImVec4(0.98f, 0.75f, 0.26f, 1.00f);
		colors[ImGuiCol_Header]                 = ImVec4(0.98f, 0.75f, 0.26f, 0.31f);
		colors[ImGuiCol_HeaderHovered]          = ImVec4(0.98f, 0.75f, 0.26f, 0.80f);
		colors[ImGuiCol_HeaderActive]           = ImVec4(0.98f, 0.75f, 0.26f, 1.00f);
		colors[ImGuiCol_SeparatorHovered]       = ImVec4(0.98f, 0.75f, 0.26f, 0.78f);
		colors[ImGuiCol_SeparatorActive]        = ImVec4(0.98f, 0.75f, 0.26f, 1.00f);
		colors[ImGuiCol_ResizeGrip]             = ImVec4(0.94f, 0.94f, 0.94f, 0.17f);
		colors[ImGuiCol_ResizeGripHovered]      = ImVec4(0.98f, 0.75f, 0.26f, 0.67f);
		colors[ImGuiCol_ResizeGripActive]       = ImVec4(0.98f, 0.75f, 0.26f, 0.95f);
		colors[ImGuiCol_TabHovered]             = ImVec4(0.98f, 0.75f, 0.26f, 0.80f);
		colors[ImGuiCol_Tab]                    = ImVec4(0.98f, 0.75f, 0.26f, 0.93f);
		colors[ImGuiCol_TabSelected]            = ImVec4(0.98f, 0.75f, 0.26f, 1.00f);
		colors[ImGuiCol_TabSelectedOverline]    = ImVec4(0.98f, 0.75f, 0.26f, 1.00f);
		colors[ImGuiCol_TabDimmed]              = ImVec4(0.94f, 0.93f, 0.92f, 0.99f);
		colors[ImGuiCol_TabDimmedSelected]      = ImVec4(0.91f, 0.86f, 0.74f, 1.00f);
		colors[ImGuiCol_TabDimmedSelectedOverline]  = ImVec4(1.00f, 0.79f, 0.26f, 0.00f);
		colors[ImGuiCol_PlotHistogram]          = ImVec4(0.98f, 0.75f, 0.26f, 1.00f);
		colors[ImGuiCol_TableHeaderBg]          = ImVec4(0.98f, 0.93f, 0.78f, 1.00f);
		colors[ImGuiCol_TableBorderStrong]      = ImVec4(0.64f, 0.62f, 0.57f, 1.00f);
		colors[ImGuiCol_TableBorderLight]       = ImVec4(0.74f, 0.72f, 0.68f, 1.00f);
		colors[ImGuiCol_TextLink]               = ImVec4(0.98f, 0.75f, 0.26f, 1.00f);
		colors[ImGuiCol_TextSelectedBg]         = ImVec4(0.98f, 0.71f, 0.26f, 0.35f);
		colors[ImGuiCol_DragDropTarget]         = ImVec4(0.98f, 0.69f, 0.26f, 0.95f);
		colors[ImGuiCol_NavCursor]              = ImVec4(0.98f, 0.73f, 0.26f, 0.80f);


		// saving style
		/*ImGuiStyle& s = ImGui::GetStyle();

		std::ofstream file( "style.imgui", std::ios::binary);

		file.write(
		reinterpret_cast<const char*>(&s),
		sizeof(ImGuiStyle)
		);*/
	}

	glLineWidth( 5.f );

	// application loop
	{
		app app;
		if ( !app.init() ) {
			SDL_GL_DestroyContext( ogl_context );
			SDL_DestroyWindow( window );
			SDL_LogError( SDL_LOG_CATEGORY_ERROR, "Error occured during app initialization." );
			return 4;
		}

		bool should_quit = false;

		while ( !should_quit ) {
			#pragma region event handling
			SDL_Event event;
			while ( SDL_PollEvent( &event ) ) {
				ImGui_ImplSDL3_ProcessEvent( &event );
				bool gui_mouse_captured = ImGui::GetIO().WantCaptureMouse;
				bool gui_keyboard_captured = ImGui::GetIO().WantCaptureKeyboard;
				
				switch ( event.type ) {
					case SDL_EVENT_QUIT:
						should_quit = true;
						break;

					case SDL_EVENT_KEY_DOWN:
						if ( !gui_keyboard_captured ) {
							app.keyboard_down( event.key );
						}
						break;

					case SDL_EVENT_KEY_UP:
						if ( !gui_keyboard_captured ) {
							app.keyboard_up( event.key );
						}
						break;

					case SDL_EVENT_MOUSE_BUTTON_DOWN:
						if ( !gui_mouse_captured ) {
							app.mouse_down( event.button );
						}
						break;

					case SDL_EVENT_MOUSE_BUTTON_UP:
						if ( !gui_mouse_captured ) {
							app.mouse_up( event.button );
						}
						break;

					case SDL_EVENT_MOUSE_WHEEL:
						if ( !gui_mouse_captured ) {
							app.mouse_scroll( event.wheel );
						}
						break;

					case SDL_EVENT_MOUSE_MOTION:
						if ( !gui_mouse_captured ) {
							app.mouse_move( event.motion );
						}
						break;

					case SDL_EVENT_WINDOW_RESIZED:
					case SDL_EVENT_WINDOW_SHOWN:
						int width, height;
						SDL_GetWindowSize( window, &width, &height );
						app.resize( width, height );
						break;
					
					default:
						app.other_event( event );
				}
			}
			#pragma endregion

			static Uint64 last_tick = SDL_GetTicks();
			Uint64 current_tick = SDL_GetTicks();
			float dt = static_cast<float>(current_tick - last_tick) / 1000.0f;
			last_tick = current_tick;

			app.update( dt );
			app.render();

			ImGui_ImplOpenGL3_NewFrame();
			ImGui_ImplSDL3_NewFrame();

			ImGui::NewFrame();
			app.render_gui();
			ImGui::Render();

			ImGui_ImplOpenGL3_RenderDrawData( ImGui::GetDrawData() );
			SDL_GL_SwapWindow( window );

		}

		app.clean();
	}

	// Quit
	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplSDL3_Shutdown();
	ImGui::DestroyContext();

	SDL_GL_DestroyContext( ogl_context );
	SDL_DestroyWindow( window );

	return 0;
}