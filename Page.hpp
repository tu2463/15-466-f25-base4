#include <glm/glm.hpp>

#include <vector>
#include <deque>
#include <string>

struct PageCommand
{
    enum Type
    {
        TO,
        GET,
        SET,
        IF
    } type;
    // for TO:
    int to_id = 0;
    // for GET/SET:
    std::string obj_name;
    int amount = 0;
    // for IF:
    // condition: supports one or more conditions
    struct Condition
    {
        std::string cond_name; // e.g., "smaller" or "larger"
        std::string cond_a;    // first arg (object name or number)
        int cond_b = 0;        // second arg (number)
    };

    // Multiple conditions are evaluated with &&
    std::vector<Condition> conditions;
    std::vector<PageCommand> subcommands;
};

struct PageOption
{
    std::string key;                   // key string the user presses (e.g., "1", "B", "G")
    std::string text;                  // label to display
    std::vector<PageCommand> commands; // commands to run when this option is chosen
};

struct Page
{
    int id = 0;
    std::string title;
    std::string description;
    std::vector<PageOption> options;
    std::vector<std::string> texts;
    std::vector<PageCommand> running_commands; // commands that run automatically when the page is entered
};