#include "Mode.hpp"

#include "Scene.hpp"
#include "Page.hpp"
#include "Sound.hpp"

#include <glm/glm.hpp>

#include <vector>
#include <deque>
#include <string>
#include <unordered_map>

struct Person {
	int bribe_cost;
	bool bribed;
	void bribe();
};

struct Student : Person
{
	int rank;
	int switch_cost;
	std::vector<int> seat; // desk_id, left_or_right
};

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

	//----- game state -----
	std::vector<Student> students;
	Person grader;
	Person proctor;
	bool exam_started = false;
	bool game_success = false;
	bool game_failure = false;
	std::vector<Page> pages;
	int current_page_id = 0;

	// declared game objects: map from object name to current integer amount
	std::unordered_map<std::string,int> objects;

	// execute a parsed page command
	bool execute_command(const PageCommand &cmd);

	// execute a sequence of commands
	// bool execute_command_sequence(const std::vector<PageCommand> &cmds);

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
