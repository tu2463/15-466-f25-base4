#include "PlayMode.hpp"

#include "LitColorTextureProgram.hpp"

#include <fstream>
#include "DrawLines.hpp"
#include "Mesh.hpp"
#include "Load.hpp"
#include "gl_errors.hpp"
#include "data_path.hpp"

#include <glm/gtc/type_ptr.hpp>
#include "gl_compile_program.hpp"

#include <random>

// FontFT font(data_path("SUSEMono-VariableFont_wght.ttf"), 30); // font and size
// TextHB textHB;

std::vector<Page> loadPages(const std::string &filename, std::unordered_map<std::string, int> &objects_out, int &start_page)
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

		// Top-level get(...) and to(...) commands executed at parse-time
		if (line.find("get(") == 0)
		{
			// parse get(name,amount)
			size_t b = line.find('(');
			size_t e = line.find(')');
			if (b != std::string::npos && e != std::string::npos && e > b)
			{
				std::string inside = line.substr(b + 1, e - b - 1);
				size_t comma = inside.find(',');
				if (comma != std::string::npos)
				{
					std::string name = inside.substr(0, comma);
					std::string amount = inside.substr(comma + 1);
					// trim
					while (!name.empty() && isspace((unsigned char)name.front()))
						name.erase(name.begin());
					while (!name.empty() && isspace((unsigned char)name.back()))
						name.pop_back();
					while (!amount.empty() && isspace((unsigned char)amount.front()))
						amount.erase(amount.begin());
					while (!amount.empty() && isspace((unsigned char)amount.back()))
						amount.pop_back();
					if (objects_out.find(name) == objects_out.end())
						objects_out[name] = 0;
					objects_out[name] += std::stoi(amount);
				}
			}
			continue;
		}
		if (line.find("to(") == 0)
		{
			// parse to(id)
			size_t b = line.find('(');
			size_t e = line.find(')');
			if (b != std::string::npos && e != std::string::npos && e > b)
			{
				start_page = std::stoi(line.substr(b + 1, e - b - 1));
			}
			continue;
		}

		if (line.find("Page:") == 0)
		{
			if (!current_page.title.empty()) // new page
			{
				printf("last page title:%s, id:%d, description:%s, options size:%zu\n",
					   current_page.title.c_str(), current_page.id, current_page.description.c_str(),
					   current_page.options.size());

				pages.push_back(current_page); // Push the previous page
			}
			current_page = Page();
			current_page.title = line.substr(6);
		}
		else if (line.find("ID:") == 0)
		{
			current_page.id = std::stoi(line.substr(4));
		}
		else if (line.find("Description:") == 0)
		{
			current_page.description = line.substr(13);
		}
		else if (line.find("Option") == 0)
		{
			// parse Option[K,{cmd1;cmd2}]: Label
			size_t p1 = line.find('[');
			size_t p2 = line.find(']');
			std::string key;
			std::string cmd_block;
			if (p1 != std::string::npos && p2 != std::string::npos && p2 > p1)
			{
				std::string inside = line.substr(p1 + 1, p2 - p1 - 1);
				size_t comma = inside.find(',');
				if (comma != std::string::npos)
				{
					key = inside.substr(0, comma);
					// trim
					while (!key.empty() && isspace((unsigned char)key.front()))
						key.erase(key.begin());
					while (!key.empty() && isspace((unsigned char)key.back()))
						key.pop_back();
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
				while (!label.empty() && isspace((unsigned char)label.front()))
					label.erase(label.begin());
			}

			PageOption opt;
			opt.key = key;
			opt.text = label;

			// parse cmd_block of form {cmd1;cmd2}
			if (!cmd_block.empty())
			{
				if (cmd_block.front() == '{')
					cmd_block.erase(cmd_block.begin());
				if (!cmd_block.empty() && cmd_block.back() == '}')
					cmd_block.pop_back();

				size_t start = 0;
				while (start < cmd_block.size())
				{
					size_t semi = cmd_block.find(';', start);
					std::string cmd = cmd_block.substr(start, semi == std::string::npos ? std::string::npos : semi - start);
					// trim
					while (!cmd.empty() && isspace((unsigned char)cmd.front()))
						cmd.erase(cmd.begin());
					while (!cmd.empty() && isspace((unsigned char)cmd.back()))
						cmd.pop_back();
					if (!cmd.empty())
					{
						PageCommand pc;
						// printf("  cmd: %s, cmd_block: %s\n", cmd.c_str(), cmd_block.c_str());
						if (cmd.find("to(") == 0)
						{
							pc.type = PageCommand::TO;
							size_t b = cmd.find('(');
							size_t e = cmd.find(')');
							if (b != std::string::npos && e != std::string::npos && e > b)
							{
								pc.to_id = std::stoi(cmd.substr(b + 1, e - b - 1));
							}
						}
						else if (cmd.find("get(") == 0)
						{
							pc.type = PageCommand::GET;
							size_t b = cmd.find('(');
							size_t e = cmd.find(')');
							if (b != std::string::npos && e != std::string::npos && e > b)
							{
								std::string inside2 = cmd.substr(b + 1, e - b - 1);
								size_t comma2 = inside2.find(',');
								if (comma2 != std::string::npos)
								{
									std::string name = inside2.substr(0, comma2);
									std::string amount = inside2.substr(comma2 + 1);
									// trim
									while (!name.empty() && isspace((unsigned char)name.front()))
										name.erase(name.begin());
									while (!name.empty() && isspace((unsigned char)name.back()))
										name.pop_back();
									while (!amount.empty() && isspace((unsigned char)amount.front()))
										amount.erase(amount.begin());
									while (!amount.empty() && isspace((unsigned char)amount.back()))
										amount.pop_back();
									pc.obj_name = name;
									pc.amount = std::stoi(amount);
								}
							}
						}
						opt.commands.push_back(pc);
					}
					if (semi == std::string::npos)
						break;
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
		else if (line.find("If[") == 0)
		{
			PageCommand pc;
			pc.type = PageCommand::IF;
			size_t cb = line.find('[');
			size_t ce = line.find(']');
			if (cb != std::string::npos && ce != std::string::npos && ce > cb)
			{
				std::string cond = line.substr(cb + 1, ce - cb - 1);

				size_t cond_smaller = cond.find("smaller(");
				if (cond_smaller != std::string::npos)
				{
					size_t pb = cond.find('(');
					size_t pe = cond.find(')');
					if (pb != std::string::npos && pe != std::string::npos && pe > pb)
					{
						std::string insidec = cond.substr(pb + 1, pe - pb - 1);
						size_t comma3 = insidec.find(',');
						if (comma3 != std::string::npos)
						{
							pc.cond_name = "smaller";
							pc.cond_a = insidec.substr(0, comma3);
							pc.cond_b = std::stoi(insidec.substr(comma3 + 1));
							while (!pc.cond_a.empty() && isspace((unsigned char)pc.cond_a.front()))
								pc.cond_a.erase(pc.cond_a.begin());
							while (!pc.cond_a.empty() && isspace((unsigned char)pc.cond_a.back()))
								pc.cond_a.pop_back();
						}
					}
				}

				size_t cond_larger = cond.find("larger(");
				if (cond_larger != std::string::npos)
				{
					size_t pb = cond.find('(');
					size_t pe = cond.find(')');
					if (pb != std::string::npos && pe != std::string::npos && pe > pb)
					{
						std::string insidec = cond.substr(pb + 1, pe - pb - 1);
						size_t comma3 = insidec.find(',');
						if (comma3 != std::string::npos)
						{
							pc.cond_name = "larger";
							pc.cond_a = insidec.substr(0, comma3);
							pc.cond_b = std::stoi(insidec.substr(comma3 + 1));
							while (!pc.cond_a.empty() && isspace((unsigned char)pc.cond_a.front()))
								pc.cond_a.erase(pc.cond_a.begin());
							while (!pc.cond_a.empty() && isspace((unsigned char)pc.cond_a.back()))
								pc.cond_a.pop_back();
						}
					}
				}

				// find : then { ... }
				size_t colon2 = line.find(':');
				if (colon2 != std::string::npos)
				{
					size_t b2 = line.find('{', colon2);
					size_t e2 = line.find('}', colon2);
					if (b2 != std::string::npos && e2 != std::string::npos && e2 > b2)
					{
						std::string sub = line.substr(b2 + 1, e2 - b2 - 1);
						// split sub by
						size_t sstart = 0;
						while (sstart < sub.size())
						{
							size_t ssemi = sub.find(';', sstart);
							std::string scmd = sub.substr(sstart, ssemi == std::string::npos ? std::string::npos : ssemi - sstart);
							while (!scmd.empty() && isspace((unsigned char)scmd.front()))
								scmd.erase(scmd.begin());
							while (!scmd.empty() && isspace((unsigned char)scmd.back()))
								scmd.pop_back();
							if (!scmd.empty())
							{
								PageCommand subc;
								if (scmd.find("to(") == 0)
								{
									subc.type = PageCommand::TO;
									size_t bb = scmd.find('('), ee = scmd.find(')');
									if (bb != std::string::npos && ee != std::string::npos)
										subc.to_id = std::stoi(scmd.substr(bb + 1, ee - bb - 1));
								}
								else if (scmd.find("get(") == 0)
								{
									subc.type = PageCommand::GET;
									size_t bb = scmd.find('('), ee = scmd.find(')');
									if (bb != std::string::npos && ee != std::string::npos)
									{
										std::string inside3 = scmd.substr(bb + 1, ee - bb - 1);
										size_t comma4 = inside3.find(',');
										if (comma4 != std::string::npos)
										{
											subc.obj_name = inside3.substr(0, comma4);
											subc.amount = std::stoi(inside3.substr(comma4 + 1));
										}
									}
								}

								pc.subcommands.push_back(subc);
							}
							if (ssemi == std::string::npos)
								break;
							sstart = ssemi + 1;
						}
					}
				}
			}
			current_page.running_commands.push_back(pc);
			printf("pushed to running_commands: IF command: cond_name:%s, cond_a:%s, cond_b:%d, subcommands size:%zu\n",
				   pc.cond_name.c_str(), pc.cond_a.c_str(), pc.cond_b, pc.subcommands.size());
		}
	}
	// Add the last page
	if (!current_page.title.empty())
	{
		pages.push_back(current_page);
	}

	return pages;
}

namespace {
    GLuint text_prog   = 0;
    GLint  text_uColor = -1;
    GLint  text_uTex   = -1;
    GLuint text_vao    = 0;
    GLuint text_vbo    = 0;
}

PlayMode::PlayMode()
{
	int start_page = 0;
	pages = loadPages(data_path("text.txt"), objects, start_page);
	current_page_id = start_page;

	for (auto &cmd : pages[current_page_id].running_commands) {
		printf("running on start: running command type: %d\n", cmd.type);
		execute_command(cmd);
	}
	
	ft = std::make_unique<FontFT>(data_path("SUSEMono-VariableFont_wght.ttf"), 48); // pick a base px size
	hb = std::make_unique<TextHB>(ft->get_ft_face());

	// ---------- simple text shader (pos.xy in NDC, uv.xy) ----------
	const char *text_vs = R"GLSL(
#version 330 core
layout(location=0) in vec2 aPos;
layout(location=1) in vec2 aUV;
out vec2 vUV;
void main() {
  vUV = aUV;
  gl_Position = vec4(aPos, 0.0, 1.0);
}
)GLSL";

	const char *text_fs = R"GLSL(
#version 330 core
in vec2 vUV;
out vec4 FragColor;
uniform sampler2D uTex;   // GL_R8 glyph texture
uniform vec3 uColor;      // text color
void main() {
  float a = texture(uTex, vUV).r;
  FragColor = vec4(uColor, a);
}
)GLSL";

	// If you already have a helper like gl_compile_program(), use it. Otherwise:
	auto compile_shader = [](GLenum type, const char *src) -> GLuint
	{
		GLuint s = glCreateShader(type);
		glShaderSource(s, 1, &src, nullptr);
		glCompileShader(s);
		GLint ok = GL_FALSE;
		glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
		if (!ok)
		{
			char log[4096];
			glGetShaderInfoLog(s, sizeof log, nullptr, log);
			fprintf(stderr, "%s\n", log);
		}
		return s;
	};
	auto link_program = [](GLuint vs, GLuint fs) -> GLuint
	{
		GLuint p = glCreateProgram();
		glAttachShader(p, vs);
		glAttachShader(p, fs);
		glLinkProgram(p);
		GLint ok = GL_FALSE;
		glGetProgramiv(p, GL_LINK_STATUS, &ok);
		if (!ok)
		{
			char log[4096];
			glGetProgramInfoLog(p, sizeof log, nullptr, log);
			fprintf(stderr, "%s\n", log);
		}
		glDetachShader(p, vs);
		glDetachShader(p, fs);
		glDeleteShader(vs);
		glDeleteShader(fs);
		return p;
	};

	GLuint vs = compile_shader(GL_VERTEX_SHADER, text_vs);
	GLuint fs = compile_shader(GL_FRAGMENT_SHADER, text_fs);
	text_prog = link_program(vs, fs);

	glUseProgram(text_prog);
	text_uColor = glGetUniformLocation(text_prog, "uColor");
	text_uTex = glGetUniformLocation(text_prog, "uTex");
	glUniform1i(text_uTex, 0); // sampler uses texture unit 0
	glUseProgram(0);

	// ---------- VAO/VBO for a single glyph quad (6 verts, pos.xy + uv.xy) ----------
	glGenVertexArrays(1, &text_vao);
	glGenBuffers(1, &text_vbo);
	glBindVertexArray(text_vao);
	glBindBuffer(GL_ARRAY_BUFFER, text_vbo);
	// allocate once; we update per glyph with glBufferSubData:
	glBufferData(GL_ARRAY_BUFFER, 6 * 4 * sizeof(float), nullptr, GL_DYNAMIC_DRAW);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *)0);
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *)(2 * sizeof(float)));
	glBindVertexArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
}

static void draw_shaped_text(const std::string &s, float px, glm::vec2 origin_ndc,
							 float aspect, FontFT &font, TextHB &shaper,
							 GLuint vao, GLuint vbo)
{
	// NDC → pixel scale: you already use a matrix that maps [-aspect,+aspect]x[-1,+1] to screen.
	// We'll place glyphs in that space by converting pixel advances to NDC deltas:
	auto run = shaper.shape(s);
	float pen_x_px = 0.0f, pen_y_px = 0.0f;

	glUseProgram(text_prog);
	glActiveTexture(GL_TEXTURE0);
	glUniform3f(text_uColor, 1.0f, 1.0f, 1.0f); // or any color you want

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	for (size_t i = 0; i < run.infos.size(); ++i)
	{
		FT_UInt gi = run.infos[i].codepoint; // hb uses "codepoint" = GLYPH INDEX *after* shaping
		auto pos = run.poss[i];
		// HarfBuzz positions are in 26.6 *font units* scaled to "pixel space" by hb-ft; divide by 64 to get px:
		float x_off = float(pos.x_offset) / 64.0f;
		float y_off = float(pos.y_offset) / 64.0f;
		float x_adv = float(pos.x_advance) / 64.0f;
		float y_adv = float(pos.y_advance) / 64.0f;

		auto const &g = font.get_glyph(gi);

		// baseline pixel position for this glyph bitmap lower-left:
		float gx = pen_x_px + x_off + g.bearing.x;
		float gy = pen_y_px + y_off - g.bearing.y; // FreeType bearing.y is top; convert to lower-left

		// // convert a pixel rect [gx,gy, gx+w, gy+h] to NDC:
		// auto to_ndc = [aspect](float x_px, float y_px) -> glm::vec2
		// {
		// 	// assume your projection is the same as DrawLines:
		// 	//  x_ndc = x_px * (2/width) * aspect? — easier: scale everything relative to a 1.0 == screen height
		// 	// We'll treat 1.0 in NDC Y as full screen height; so pixels->NDC: y_px -> (y_px / screen_height)*2
		// 	// But we don't have screen height here. Instead, rely on caller to pass origin_ndc computed in same space.
		// 	return glm::vec2(x_px, y_px); // we'll embed pixels as “NDC-like” units by scaling elsewhere if desired
		// };

		float x0 = origin_ndc.x + (gx / 540.0f) * 1.0f * aspect; // 540 = half of a 1080p height: tweak scale
		float y0 = origin_ndc.y + (gy / 540.0f);
		float x1 = origin_ndc.x + ((gx + g.size.x) / 540.0f) * aspect;
		float y1 = origin_ndc.y + ((gy + g.size.y) / 540.0f);

		float verts[6 * 4] = {
			x0, y0, 0.0f, 0.0f,
			x1, y0, 1.0f, 0.0f,
			x1, y1, 1.0f, 1.0f,
			x0, y0, 0.0f, 0.0f,
			x1, y1, 1.0f, 1.0f,
			x0, y1, 0.0f, 1.0f};

		glBindTexture(GL_TEXTURE_2D, g.tex);
		glBindVertexArray(vao);
		glBindBuffer(GL_ARRAY_BUFFER, vbo);
		glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(verts), verts);
		// bind your textured shader & uniforms here (proj already set from your main draw)
		glDrawArrays(GL_TRIANGLES, 0, 6);

		pen_x_px += x_adv;
		pen_y_px += y_adv; // usually 0 for horizontal
	}
	glDisable(GL_BLEND);
	glUseProgram(0);
}

// PlayMode::PlayMode()
// {
// 	// ft = std::make_unique<FontFT>(data_path("SUSEMono-VariableFont_wght.ttf"), 48); // pick a base px size
// 	// hb = std::make_unique<TextHB>(ft->get_ft_face());

// 	// // make a simple dynamic quad vbo: 6 verts (pos2, uv2) per glyph
// 	// glGenVertexArrays(1, &text_vao);
// 	// glGenBuffers(1, &text_vbo);
// 	// glBindVertexArray(text_vao);
// 	// glBindBuffer(GL_ARRAY_BUFFER, text_vbo);
// 	// glBufferData(GL_ARRAY_BUFFER, 6 * 4 * sizeof(float), nullptr, GL_DYNAMIC_DRAW); // will update per glyph

// 	// Load the pages from the text file; also initialize objects and starting page
// 	int start_page = 0;
// 	pages = loadPages(data_path("text.txt"), objects, start_page);
// 	current_page_id = start_page;

// 	for (auto &cmd : pages[current_page_id].running_commands) {
// 		printf("running on start: running command type: %d\n", cmd.type);
// 		execute_command(cmd);
// 	}
// }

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
			// printf("option key[0]: %c, evt.key.key: %c\n", opt.key.empty() ? '?' : opt.key[0], (char)evt.key.key);
			if (!opt.key.empty() && opt.key[0] == (char)evt.key.key)
			{
				// start executing this option's command sequence
				// push commands into the queue in-order
				for (auto &cmd : opt.commands)
					// 	command_queue.push_back(cmd);
					// run sequence until it blocks on a wait'
					execute_command(cmd);
				// execute_command_sequence({});
			}
		}
	}
	return false;
}

void PlayMode::update(float elapsed)
{
	// no-op: wait() removed, nothing to resume
}

void PlayMode::draw(glm::uvec2 const &drawable_size)
{
	// Clear frame so old UI (text) from previous pages doesn't persist.
	// This ensures when the page changes, the old text is removed before drawing the new page.
	// glClearColor(0.5f, 0.5f, 0.5f, 1.0f);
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

	constexpr float H = 0.05f;
	// constexpr float H_title = H * 1.6f;
	// constexpr float H_description = H * 0.8f;
	constexpr float H_header = H;
	// constexpr float line_spacing = H * 1.5f;
	constexpr float margin_left = H;
	constexpr float margin_top = 4.0f * H;

	int money_amount = 0;
	int rank_amount = 12;
	auto it_m = objects.find("money");
	if (it_m != objects.end())
		money_amount = it_m->second;
	auto it_r = objects.find("rank");
	if (it_r != objects.end())
		rank_amount = it_r->second;
	lines.draw_text("Money: " + std::to_string(money_amount) + "   Expected rank: " + std::to_string(rank_amount),
					glm::vec3(-aspect + margin_left, +1.0f - margin_top, 0.0), glm::vec3(H_header, 0.0f, 0.0f), glm::vec3(0.0f, H_header, 0.0f));

	// constexpr float title_margin_top = margin_top + H * 3.0f;
	// lines.draw_text("You are at: " + current_page.title, glm::vec3(-aspect + margin_left, +1.0f - title_margin_top, 0.0), glm::vec3(H_title, 0.0f, 0.0f), glm::vec3(0.0f, H_title, 0.0f));
	// lines.draw_text(current_page.description, glm::vec3(-aspect + margin_left, +1.0f - title_margin_top - line_spacing, 0.0), glm::vec3(H_description, 0.0f, 0.0f), glm::vec3(0.0f, H_description, 0.0f));

	// constexpr float text_margin_top = title_margin_top + H * 2.0f;
	// for (int i = 0; i < current_page.texts.size(); ++i)
	// {
	// 	const std::string &text = current_page.texts[i];
	// 	lines.draw_text(text, glm::vec3(-aspect + margin_left, +1.0f - text_margin_top - line_spacing * (2.0f + i), 0.0), glm::vec3(H, 0.0f, 0.0f), glm::vec3(0.0f, H, 0.0f));
	// }

	// title near top:
	draw_shaped_text(current_page.title, 48.0f, /*origin*/ glm::vec2(-0.9f * aspect, +0.85f),
					 aspect, *ft, *hb, text_vao, text_vbo);

	// description below:
	draw_shaped_text(current_page.description, 36.0f, glm::vec2(-0.9f * aspect, +0.65f),
					 aspect, *ft, *hb, text_vao, text_vbo);

	// options + “Text: --” lines:
	float y = +0.45f;
	for (auto const &text : current_page.texts)
	{
		draw_shaped_text(text, 32.0f, glm::vec2(-0.9f * aspect, y),
						 aspect, *ft, *hb, text_vao, text_vbo);
		y -= 0.10f * 2.0f; // spacing
	}

	GL_ERRORS();
}

bool PlayMode::inClassroom() const
{
	return current_page_id == 0;
}

bool PlayMode::execute_command(const PageCommand &cmd)
{
	if (cmd.type == PageCommand::TO)
	{
		current_page_id = cmd.to_id;
		printf("to(%d) -> index %d\n", cmd.to_id, current_page_id);
		// clear any queued commands (so IFs that triggered a to() stop other IFs)
		// command_queue.clear();
		// // when entering a page, run its running_commands (push to queue and execute)
		// for (auto &onc : pages[current_page_id].running_commands)
		// 	command_queue.push_back(onc);
		// execute_command_sequence({});
		for (auto &cmd : pages[current_page_id].running_commands) {
			printf("running on to(): running command type: %d\n", cmd.type);
			if (execute_command(cmd)) break;
		}
	}
	else if (cmd.type == PageCommand::GET)
	{
		// if object name starts with "deskmate", remove any existing deskmate the player has
		if (cmd.obj_name.rfind("deskmate", 0) == 0)
		{
			// find any existing deskmate key and clear it
			std::string existing;
			for (auto &p : objects)
			{
				if (p.first.rfind("deskmate", 0) == 0 && p.second != 0)
				{
					existing = p.first;
					break;
				}
			}
			if (!existing.empty())
			{
				// remove the old deskmate
				objects[existing] = 0;
				printf("replaced existing %s\n", existing.c_str());
			}
		}

		// ensure object exists
		if (objects.find(cmd.obj_name) == objects.end())
			objects[cmd.obj_name] = 0;
		objects[cmd.obj_name] += cmd.amount;

		if (objects["money"] < 0)
		{
			current_page_id = 14; // game failure
		}

		if (objects["rank"] <= 0)
		{
			objects["rank"] = 1;
		}

		printf("get(%s, %d) => %d\n", cmd.obj_name.c_str(), cmd.amount, objects[cmd.obj_name]);
		printf("objects now:");
		for (auto &p : objects)
		{
			printf(" %s=%d", p.first.c_str(), p.second);
		}
		printf("\n");
	}
	else if (cmd.type == PageCommand::IF)
	{
		// evaluate condition
		bool cond = false;
		if (cmd.cond_name == "smaller" || cmd.cond_name == "larger")
		{
			int aval = 0;
			// cond_a can be an integer literal or an object name
			bool is_number = !cmd.cond_a.empty() && (isdigit((unsigned char)cmd.cond_a[0]) || cmd.cond_a[0] == '-');
			if (is_number)
				aval = std::stoi(cmd.cond_a);
			else
			{
				auto it = objects.find(cmd.cond_a);
				if (it != objects.end())
					aval = it->second;
			}
			if (cmd.cond_name == "smaller")
				cond = (aval < cmd.cond_b);
			else if (cmd.cond_name == "larger")
				cond = (aval > cmd.cond_b);
		}
		printf("IF %s(%s,%d) => %s\n", cmd.cond_name.c_str(), cmd.cond_a.c_str(), cmd.cond_b, cond ? "true" : "false");
		if (cond)
		{
			// push subcommands to front in order
			for (auto &subcmd : cmd.subcommands) {
				printf("  subcommand type: %d\n", subcmd.type);
				execute_command(subcmd);
			}
			return true;

		}
	}
	return false;
}