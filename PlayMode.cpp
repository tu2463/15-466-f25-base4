#include "PlayMode.hpp"

#include "LitColorTextureProgram.hpp"

#include <fstream>
#include "DrawLines.hpp"
#include "Mesh.hpp"
#include "Load.hpp"
// #include "FontFT.hpp"
// #include "TextHB.hpp"
#include "gl_errors.hpp"
#include "data_path.hpp"

#include <glm/gtc/type_ptr.hpp>

#include <random>

// Load<Sound::Sample> dusty_floor_sample(LoadTagDefault, []() -> Sound::Sample const *
// 									   { return new Sound::Sample(data_path("dusty-floor.opus")); });

// Load<Sound::Sample> honk_sample(LoadTagDefault, []() -> Sound::Sample const *
// 								{ return new Sound::Sample(data_path("honk.wav")); });

// FontFT font(data_path("SUSEMono-VariableFont_wght.ttf"), 30); // font and size
// TextHB textHB;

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
		printf("line: %s\n", line.c_str());
		if (line.empty())
		{
			continue;
		}

		// If line starts with "Page:", it's a new page
		if (line.find("Page:") == 0)
		{
			if (!current_page.title.empty())
			{
				// printf("last page title:%s, id:%d, description:%s, options size:%zu\n",
				// current_page.title.c_str(), current_page.id, current_page.description.c_str(),
				// current_page.options.size());

				pages.push_back(current_page); // Push the previous page
			}
			current_page = Page();
			current_page.title = line.substr(6); // Extract page name
		}
		else if (line.find("ID:") == 0)
		{
			current_page.id = std::stoi(line.substr(3));
		}
		// If line starts with "Description:", it's the description for the current page
		else if (line.find("Description:") == 0)
		{
			current_page.description = line.substr(13);
		}
		else if (line.find("Option") == 0)
		{
			std::string option_key = line.substr(7, 1); // Assuming single character keys like "1", "2", "B"
			std::string option_text = line.substr(11); // Extract option text after "Option(X): "
			current_page.options.push_back({option_key, option_text});
			current_page.texts.push_back(line.substr(11)); // An option is also a text to render
		}
		else if (line.find("Text:") == 0)
		{
			current_page.texts.push_back(line.substr(6));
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
			// if (honk_oneshot)
			// 	honk_oneshot->stop();
			// honk_oneshot = Sound::play_3D(*honk_sample, 0.3f, glm::vec3(4.6f, -7.8f, 6.9f)); // hardcoded position of front of car, from blender
		}

		if (inClassroom())
		{
			switch (evt.key.key)
			{
			case SDLK_1:
				current_page_id = 1;
				return true;
			case SDLK_2:
				current_page_id = 2;
				return true;
			case SDLK_3:
				current_page_id = 3;
				return true;
			case SDLK_4:
				current_page_id = 4;
				return true;
			case SDLK_5:
				current_page_id = 5;
				return true;
			case SDLK_6:
				current_page_id = 6;
				return true;
			case SDLK_7:
				current_page_id = 7;
				return true;
			case SDLK_8:
				current_page_id = 8;
				return true;
			case SDLK_9:
				current_page_id = 9;
				return true;
			// case SDLK_a:
			case SDLK_A:
				current_page_id = 10;
				return true;
			// case SDLK_b:
			case SDLK_B:
				current_page_id = 11;
				return true;
			// case SDLK_g:
			case SDLK_G:
				current_page_id = 12;
				return true;
			// case SDLK_p:
			case SDLK_P:
				current_page_id = 13;
				return true;
			default:
				break;
			}
		}
	}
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
	// Clear frame so old UI (text) from previous pages doesn't persist.
	// This ensures when the page changes, the old text is removed before drawing the new page.
	glClearColor(0.5f, 0.5f, 0.5f, 1.0f);
	glClearDepth(1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	// Setup for DrawLines (UI rendering):
	glDisable(GL_DEPTH_TEST);
	float aspect = float(drawable_size.x) / float(drawable_size.y);
	// float drop_shadow_offset = 2.0f / drawable_size.y;
	DrawLines lines(glm::mat4(
		1.0f / aspect, 0.0f, 0.0f, 0.0f,
		0.0f, 1.0f, 0.0f, 0.0f,
		0.0f, 0.0f, 1.0f, 0.0f,
		0.0f, 0.0f, 0.0f, 1.0f));

	

	Page current_page = pages[current_page_id];
	// printf("current_page title:%s, id:%d, description:%s, options size:%zu\n",
	// 	   current_page.title.c_str(), current_page.id, current_page.description.c_str(),
	// 	   current_page.options.size());

	constexpr float H = 0.09f;
	constexpr float H_title = H * 1.6f;;
	constexpr float H_description = H * 0.5f;
	constexpr float line_spacing = H * 1.5f;
	constexpr float margin_left = 0.5 * H;
	constexpr float margin_top = 3.0f * H;

	lines.draw_text("You are at: " + current_page.title, glm::vec3(-aspect + margin_left, +1.0f - margin_top, 0.0), glm::vec3(H_title, 0.0f, 0.0f), glm::vec3(0.0f, H_title, 0.0f));
	lines.draw_text(current_page.description, glm::vec3(-aspect + margin_left, +1.0f - margin_top - line_spacing * 1.0f, 0.0), glm::vec3(H_description, 0.0f, 0.0f), glm::vec3(0.0f, H_description, 0.0f));

	constexpr float text_margin_top = margin_top + H * 2.0f;
	for (int i = 0; i < current_page.texts.size(); ++i)
	{
		const std::string &text = current_page.texts[i];
		lines.draw_text(text, glm::vec3(-aspect + margin_left, +1.0f - text_margin_top - line_spacing * (2.0f + i), 0.0), glm::vec3(H, 0.0f, 0.0f), glm::vec3(0.0f, H, 0.0f));
	}

	GL_ERRORS();
}

// glm::vec3 PlayMode::get_leg_tip_position() {
// 	//the vertex position here was read from the model in blender:
// 	return lower_leg->make_world_from_local() * glm::vec4(-1.26137f, -11.861f, 0.0f, 1.0f);
// }

bool PlayMode::inClassroom() const {
    return current_page_id == 0;
}
