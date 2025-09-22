#include <glm/glm.hpp>

#include <vector>
#include <deque>

struct Page {
    std::string title;
    std::string description;
    std::vector<std::pair<std::string, std::string>> options; // e.g., { "1", "Student 1" }, the first is the keyboard input
    std::vector<std::string> texts;
    int id = 0;
};