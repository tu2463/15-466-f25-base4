#include "PlayMode.hpp"

#include "LitColorTextureProgram.hpp"

#include <fstream>
#include "DrawLines.hpp"
#include "Mesh.hpp"
#include "Load.hpp"
#include "gl_errors.hpp"
#include "data_path.hpp"

#include <glm/gtc/type_ptr.hpp>

#include <random>

Load<Sound::Sample> dusty_floor_sample(LoadTagDefault, []() -> Sound::Sample const *
									   { return new Sound::Sample(data_path("dusty-floor.opus")); });

Load<Sound::Sample> honk_sample(LoadTagDefault, []() -> Sound::Sample const *
								{ return new Sound::Sample(data_path("honk.wav")); });

std::vector<Page> loadPages(const std::string &filename)
{
	std::vector<Page> pages;
	std::ifstream file(filename);

	if (!file.is_open())
	{
		throw std::runtime_error("Failed to open text file.");
	}

	std::string line;
	Page current_page;

	while (std::getline(file, line))
	{
		// Skip empty lines
		if (line.empty())
		{
			continue;
		}

		// If line starts with "Page:", it's a new page
		if (line.find("Page:") == 0)
		{
			if (!current_page.title.empty())
			{
				pages.push_back(current_page); // Push the previous page
			}
			current_page = Page();
			current_page.title = line.substr(7); // Extract page name
		}
		else if (line.find("ID:") == 0)
		{
			current_page.id = std::stoi(line.substr(3));
		}
		// If line starts with "Description:", it's the description for the current page
		else if (line.find("Description:") == 0)
		{
			current_page.description = line.substr(12); // Extract description
		}
		// If line starts with "Option:", it's an option for the current page
		else if (line.find("Option:") == 0)
		{
			current_page.options.push_back(line.substr(8)); // Extract option
		}
		// If line starts with "Text:", it's just a line of text
		else if (line.find("Text: --") == 0)
		{
			current_page.textLines.push_back(line.substr(8)); // Extract text line
		}
	}

	// Add the last page
	if (!current_page.title.empty())
	{
		pages.push_back(current_page);
	}

	return pages;
}

PlayMode::PlayMode()
{
	// Load the pages from the text file
	pages = loadPages(data_path("text.txt"));
}

PlayMode::~PlayMode()
{
}

bool PlayMode::handle_event(SDL_Event const &evt, glm::uvec2 const &window_size)
{

	if (evt.type == SDL_EVENT_KEY_DOWN)
	{
		if (evt.key.key == SDLK_ESCAPE)
		{
			SDL_SetWindowRelativeMouseMode(Mode::window, false);
			return true;
		}
		else if (evt.key.key == SDLK_A)
		{
			left.downs += 1;
			left.pressed = true;
			return true;
		}
		else if (evt.key.key == SDLK_D)
		{
			right.downs += 1;
			right.pressed = true;
			return true;
		}
		else if (evt.key.key == SDLK_W)
		{
			up.downs += 1;
			up.pressed = true;
			return true;
		}
		else if (evt.key.key == SDLK_S)
		{
			down.downs += 1;
			down.pressed = true;
			return true;
		}
		else if (evt.key.key == SDLK_SPACE)
		{
			if (honk_oneshot)
				honk_oneshot->stop();
			honk_oneshot = Sound::play_3D(*honk_sample, 0.3f, glm::vec3(4.6f, -7.8f, 6.9f)); // hardcoded position of front of car, from blender
		}
	}
	else if (evt.type == SDL_EVENT_KEY_UP)
	{
		if (evt.key.key == SDLK_A)
		{
			left.pressed = false;
			return true;
		}
		else if (evt.key.key == SDLK_D)
		{
			right.pressed = false;
			return true;
		}
		else if (evt.key.key == SDLK_W)
		{
			up.pressed = false;
			return true;
		}
		else if (evt.key.key == SDLK_S)
		{
			down.pressed = false;
			return true;
		}
	}
	// else if (evt.type == SDL_EVENT_MOUSE_BUTTON_DOWN)
	// {
	// 	if (SDL_GetWindowRelativeMouseMode(Mode::window) == false)
	// 	{
	// 		SDL_SetWindowRelativeMouseMode(Mode::window, true);
	// 		return true;
	// 	}
	// }

	return false;
}

void PlayMode::update(float elapsed)
{
	// // reset button press counters:
	// left.downs = 0;
	// right.downs = 0;
	// up.downs = 0;
	// down.downs = 0;
}

void PlayMode::draw(glm::uvec2 const &drawable_size)
{
	// Setup for DrawLines (UI rendering):
	glDisable(GL_DEPTH_TEST);
	float aspect = float(drawable_size.x) / float(drawable_size.y);
	// float drop_shadow_offset = 2.0f / drawable_size.y;
	DrawLines lines(glm::mat4(
		1.0f / aspect, 0.0f, 0.0f, 0.0f,
		0.0f, 1.0f, 0.0f, 0.0f,
		0.0f, 0.0f, 1.0f, 0.0f,
		0.0f, 0.0f, 0.0f, 1.0f));

	// Render current page
	// const Page &page = pages[current_page.id];
	float y_offset = 0.8f;

	// Render page title
	lines.draw_text(current_page.title, glm::vec3(0.0f, y_offset, 0.0f), glm::vec3(0.1f, 0, 0));
	y_offset -= 0.1f;

	// Render page description
	lines.draw_text(current_page.description, glm::vec3(0.0f, y_offset, 0.0f), glm::vec3(0.08f, 0, 0));
	y_offset -= 0.15f;

	// Render options
	for (const std::string &option : current_page.options)
	{
		lines.draw_text(option, glm::vec3(0.0f, y_offset, 0.0f), glm::vec3(0.08f, 0, 0));
		y_offset -= 0.1f; // Adjust for next option
	}

	// Render text lines (optional)
	for (const std::string &text : current_page.textLines)
	{
		lines.draw_text(text, glm::vec3(0.0f, y_offset, 0.0f), glm::vec3(0.08f, 0, 0));
		y_offset -= 0.1f; // Adjust for next line of text
	}

	GL_ERRORS();
}

// glm::vec3 PlayMode::get_leg_tip_position() {
// 	//the vertex position here was read from the model in blender:
// 	return lower_leg->make_world_from_local() * glm::vec4(-1.26137f, -11.861f, 0.0f, 1.0f);
// }
