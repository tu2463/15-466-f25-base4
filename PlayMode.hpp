#include "Mode.hpp"

#include "Scene.hpp"
#include "Page.hpp"
#include "Sound.hpp"
#include "FontFT.hpp"
#include "TextHB.hpp"

#include <glm/glm.hpp>

#include <vector>
#include <deque>
#include <string>
#include <unordered_map>

struct PlayMode : Mode {
	PlayMode();
	virtual ~PlayMode();

	// return true when the current scene is the classroom UI (used to enable
	// keyboard shortcuts that switch between student/teacher pages)
	bool inClassroom() const;

	//functions called by main loop:
	virtual bool handle_event(SDL_Event const &, glm::uvec2 const &window_size) override;
	virtual void update(float elapsed) override;
	virtual void draw(glm::uvec2 const &drawable_size) override;

	// -- font rendering --
	std::unique_ptr<FontFT> ft;
	std::unique_ptr<TextHB> hb;

	// // --- HB/FT text rendering state ---
	// GLuint text_prog = 0;	// shader program for glyph quads
	// GLint text_uColor = -1; // uniform location for text color
	// GLint text_uTex = -1;	// uniform location for sampler2D
	// GLuint text_vao = 0;	// VAO for a glyph quad
	// GLuint text_vbo = 0;	// VBO for a glyph quad (6 verts)

	//----- game state -----
	std::vector<Page> pages;
	int current_page_id = 0;

	// declared game objects: map from object name to current integer amount
	std::unordered_map<std::string,int> objects;

	// execute a parsed page command
	bool execute_command(const PageCommand &cmd);

	// queued command sequence state (commands being executed stepwise)
	std::deque<PageCommand> command_queue;

	//input tracking:
	struct Button {
		uint8_t downs = 0;
		uint8_t pressed = 0;
	} left, right, down, up;

	// glm::vec3 get_leg_tip_position();

	//music coming from the tip of the leg (as a demonstration):
	// std::shared_ptr< Sound::PlayingSample > leg_tip_loop;

	//car honk sound:
	std::shared_ptr< Sound::PlayingSample > honk_oneshot;
	
	//camera:
	Scene::Camera *camera = nullptr;

};
