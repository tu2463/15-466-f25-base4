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

std::vector<Page> loadPages(const std::string &filename, std::unordered_map<std::string,int> &objects_out)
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

		// Object declaration lines: "Object: name"
		if (line.find("Object:") == 0) {
			std::string obj = line.substr(7);
			// trim whitespace
			while (!obj.empty() && isspace((unsigned char)obj.front())) obj.erase(obj.begin());
			while (!obj.empty() && isspace((unsigned char)obj.back())) obj.pop_back();
			if (!obj.empty()) objects_out[obj] = 0; // declare with default 0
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
			// parse Option[K,{cmd1;cmd2}]: Label
			// find '[' and ']'
			size_t p1 = line.find('[');
			size_t p2 = line.find(']');
			std::string key;
			std::string cmd_block;
			if (p1 != std::string::npos && p2 != std::string::npos && p2 > p1)
			{
				// extract between parentheses
				std::string inside = line.substr(p1 + 1, p2 - p1 - 1);
				// inside may be like "1,{to(1)}" or "G,{to(12)}"
				size_t comma = inside.find(',');
				if (comma != std::string::npos)
				{
					key = inside.substr(0, comma);
					// trim
					while (!key.empty() && isspace((unsigned char)key.front())) key.erase(key.begin());
					while (!key.empty() && isspace((unsigned char)key.back())) key.pop_back();
					cmd_block = inside.substr(comma + 1);
				}
				else
				{
					key = inside;
				}
			}
			// label text after "): " or after "):"
			std::string label;
			size_t colon = line.find(":", p2);
			if (colon != std::string::npos)
			{
				label = line.substr(colon + 1);
				while (!label.empty() && isspace((unsigned char)label.front())) label.erase(label.begin());
			}

			PageOption opt;
			opt.key = key;
			opt.text = label;

			// parse cmd_block of form {cmd1;cmd2}
			if (!cmd_block.empty()) {
				// strip braces if present
				if (cmd_block.front() == '{') cmd_block.erase(cmd_block.begin());
				if (!cmd_block.empty() && cmd_block.back() == '}') cmd_block.pop_back();

				// split by ';'
				size_t start = 0;
				while (start < cmd_block.size()) {
					size_t semi = cmd_block.find(';', start);
					std::string cmd = cmd_block.substr(start, semi == std::string::npos ? std::string::npos : semi - start);
					// trim
					while (!cmd.empty() && isspace((unsigned char)cmd.front())) cmd.erase(cmd.begin());
					while (!cmd.empty() && isspace((unsigned char)cmd.back())) cmd.pop_back();
					if (!cmd.empty()) {
						PageCommand pc;
						printf("  cmd: %s, cmd_block: %s\n", cmd.c_str(), cmd_block.c_str());
						if (cmd.find("to(") == 0) {
							pc.type = PageCommand::TO;
							size_t b = cmd.find('(');
							size_t e = cmd.find(')');
							if (b!=std::string::npos && e!=std::string::npos && e>b) {
								pc.to_id = std::stoi(cmd.substr(b+1, e-b-1));
							}
						} else if (cmd.find("get(") == 0) {
							pc.type = PageCommand::GET;
							size_t b = cmd.find('(');
							size_t e = cmd.find(')');
							if (b!=std::string::npos && e!=std::string::npos && e>b) {
								std::string inside = cmd.substr(b+1, e-b-1);
								size_t comma2 = inside.find(',');
								if (comma2!=std::string::npos) {
									std::string name = inside.substr(0, comma2);
									std::string amount = inside.substr(comma2+1);
									// trim
									while (!name.empty() && isspace((unsigned char)name.front())) name.erase(name.begin());
									while (!name.empty() && isspace((unsigned char)name.back())) name.pop_back();
									while (!amount.empty() && isspace((unsigned char)amount.front())) amount.erase(amount.begin());
									while (!amount.empty() && isspace((unsigned char)amount.back())) amount.pop_back();
									pc.obj_name = name;
									pc.amount = std::stoi(amount);
								}
							}
						}
						opt.commands.push_back(pc);
					}
					if (semi==std::string::npos) break;
					start = semi + 1;
				}
			}

			current_page.options.push_back(opt);
			current_page.texts.push_back(label); // An option is also a text to render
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
	pages = loadPages(data_path("text.txt"), objects);
}

PlayMode::~PlayMode()
{
}

bool PlayMode::handle_event(SDL_Event const &evt, glm::uvec2 const &window_size)
{
	if (evt.type == SDL_EVENT_KEY_DOWN)
	{
		Page &page = pages[current_page_id];
		for (auto &opt : page.options)
		{
			printf("option key[0]: %c, evt.key.key: %c\n", opt.key.empty() ? '?' : opt.key[0], (char)evt.key.key);
			if (!opt.key.empty() && opt.key[0] == (char)evt.key.key)
			{
				for (auto &cmd : opt.commands)
					execute_command(cmd);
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

void PlayMode::execute_command(const PageCommand &cmd) {
	if (cmd.type == PageCommand::TO) {
		// change page
		current_page_id = cmd.to_id;
		printf("to(%d)\n", current_page_id);
	} else if (cmd.type == PageCommand::GET) {
		// ensure object exists
		if (objects.find(cmd.obj_name) == objects.end()) objects[cmd.obj_name] = 0;
		objects[cmd.obj_name] += cmd.amount;
		printf("get(%s, %d) => %d\n", cmd.obj_name.c_str(), cmd.amount, objects[cmd.obj_name]);
	}
}
