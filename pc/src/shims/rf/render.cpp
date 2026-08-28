#include <algorithm>
#include <cctype>
#include <cstring>
#include <string>

#include <SDL3/SDL.h>
#include <SDL3/SDL_hints.h>

#include "rainfall/input/backend/input_backend.h"

#include "rainfall/render/backend.h"
#include "rainfall/render/rf/rf_renderer.h"

#include "cr/cr.hpp"

#include "cr/utility/log.hpp"

CR_FILENAME_LOGGER();

enum class RenderBackend {
	OpenGL,
	Auto,
	SDL3GPU,
	Unknown
};

static RenderBackend parseBackend(const std::string& backend)
{
	std::string norm = backend;
	std::transform(norm.begin(), norm.end(), norm.begin(),
	               [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

	if (norm == "opengl" || norm == "gl") {
		return RenderBackend::OpenGL;
	}
	if (norm == "auto" || norm.empty()) {
		return RenderBackend::Auto;
	}
	if (norm == "sdl3gpu" ||
	    norm == "vulkan" ||
	    norm == "metal" ||
	    norm == "d3d12" ||
	    norm == "d3d11" ||
	    norm == "direct3d11" ||
	    norm == "direct3d12") {
		return RenderBackend::SDL3GPU;
	}
	return RenderBackend::Unknown;
}

static void clearColor(float* r, float* g, float* b, float* a)
{
	*r = 0.0f;
	*g = 0.0f;
	*b = 0.0f;
	*a = 1.0f;
}

// note: this should always forward to cr::rf::* functions
void on_event(void* event)
{
	const SDL_Event* sdlEvent = static_cast<const SDL_Event*>(event);

	const bool openKeyPressed =
	    sdlEvent->type == SDL_EVENT_KEY_DOWN && !sdlEvent->key.repeat
	    && sdlEvent->key.scancode == SDL_SCANCODE_ESCAPE;
	const bool toggleButtonPressed =
	    sdlEvent->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN
	    && sdlEvent->gbutton.button == SDL_GAMEPAD_BUTTON_BACK;

    cr::rf::input::rcvEvents(event);
}

RFRendererConfig cr::rf::initConfig(std::string& cache_dir, std::string& backend)
{
	RFRendererConfig config;
	memset(&config, 0, sizeof(config));
	config.gameWidth      = 640;
	config.gameHeight     = 480;
	config.windowWidth    = Config::display.width;
	config.windowHeight   = Config::display.height;
	config.renderScale    = Config::display.render_scale;
	config.windowMode     = RF_WINDOW_MODE_WINDOWED;
	config.windowTitle    = APP_NAME;
	config.getClearColor  = clearColor;
	config.onEvent        = on_event;
	/*config.onSwapchainOverlay =
	    (void (*)(void*, void*, void*, int, int))pc_menu_draw_swapchain_overlay;
	config.onGLPresentOverlay = pc_menu_draw_gl_overlay;*/
	config.shaderCacheDir = cache_dir.c_str();
#if HAS_SDL3_GPU
	config.backendChoice = RF_BACKEND_CHOICE_AUTO;
	const RenderBackend choice = parseBackend(backend);
	switch (choice) {
	case RenderBackend::OpenGL:
		config.backendChoice = RF_BACKEND_CHOICE_OPENGL;
		break;
	case RenderBackend::Auto:
		config.backendChoice = RF_BACKEND_CHOICE_AUTO;
		break;
	case RenderBackend::SDL3GPU:
		config.backendChoice = RF_BACKEND_CHOICE_SDL3GPU;
		if (backend != "auto") {
			SDL_SetHint(SDL_HINT_GPU_DRIVER, backend.c_str());
			LOG_INFO("[GPU] Requesting backend: {}", backend);
		}
#if defined(__APPLE__)
		else {
			SDL_SetHint(SDL_HINT_GPU_DRIVER, "metal");
		}
#endif
		SDL_SetHint(SDL_HINT_HIDAPI_IGNORE_DEVICES, "0x1e71/0x0000");
		break;
	case RenderBackend::Unknown:
		LOG_INFO("[GPU] Unknown backend: {}", backend);
		break;
	}
#else
	if (backend != "auto") {
		LOG_ERROR("Your device only supports OpenGL. Setting a backend ({}) does nothing.", backend);
	}
	config.backendChoice = RF_BACKEND_CHOICE_OPENGL;
#endif
	config.windowMode = Config::display.window_mode;
	return config;
}
