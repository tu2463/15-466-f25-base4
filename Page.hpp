#include <glm/glm.hpp>

#include <vector>
#include <deque>
#include <string>

// Simple command model for page options. Each option may carry zero or more commands
// that will be executed in order when the option is selected.
struct PageCommand {
    enum Type { TO, GET, SET, IF } type;
    // for TO:
    int to_id = 0;
    // for GET/SET:
    std::string obj_name;
    int amount = 0;
    // for IF:
    // condition: currently only supports smaller(name, value) and larger(name, value)
    std::string cond_name; // e.g., "smaller"
    std::string cond_a; // first arg (object name or number)
    int cond_b = 0; // second arg (number)
    std::vector<PageCommand> subcommands;
};

struct PageOption {
    std::string key;                // key string the user presses (e.g., "1", "B", "G")
    std::string text;               // label to display
    std::vector<PageCommand> commands; // commands to run when this option is chosen
};

struct Page {
    int id = 0;
    std::string title;
    std::string description;
    std::vector<PageOption> options; // structured options
    std::vector<std::string> texts;
    std::vector<PageCommand> running_commands; // commands that run automatically when the page is entered (in order)
    
};