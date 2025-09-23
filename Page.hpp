#include <glm/glm.hpp>

#include <vector>
#include <deque>
#include <string>

// Simple command model for page options. Each option may carry zero or more commands
// that will be executed in order when the option is selected.
struct PageCommand {
    enum Type { TO, GET } type;
    // for TO:
    int to_id = 0;
    // for GET:
    std::string obj_name;
    int amount = 0;
};

struct PageOption {
    std::string key;                // key string the user presses (e.g., "1", "B", "G")
    std::string text;               // label to display
    std::vector<PageCommand> commands; // commands to run when this option is chosen
};

struct Page {
    std::string title;
    std::string description;
    std::vector<PageOption> options; // structured options
    std::vector<std::string> texts;
    int id = 0;
};